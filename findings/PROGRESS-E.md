## 2026-12-09 01:12 UTC (session 13)

- What I looked at this session: FOCUS.md, ../GOAL.md, PROGRESS-E sessions 1-12. Targeted
  the open sea-floor desync observation from session 9 (observation (a)) and the
  type-67 producer gate, using the existing dumps e8_570ba0.txt, e9_14057abf0.txt and
  e8_852eb0.txt (no new r2/objdump needed; re-derived the gate and scalar-copy
  sequences). No Ghidra/REA per FOCUS. Binary SHA-256 prefix re-verified
  `d854d69835917fc5`. SYMBOLS-E/TYPES-E not appended (no new function names; the
  relevant functions 0x14057abf0 / 0x140570ba0 / 0x140852eb0 are already named and
  their layouts already in TYPES-E v1-v12; only a missing field copy is reported).

- Concrete findings:

  1. **Sea-floor desync bug shape CONFIRMED (proposed fix, not applied).**
     `tile_entry_activate_holder_subtype1 0x14057abf0` copies five of the six
     tiledef tail scalars from the large tile into the holder, but skips
     sea_floor_height:
     - large+0x288 (is_island)    -> holder+0xbc  @0x14057ad98-9f
     - large+0x289 (is_volcanic)  -> holder+0xbd  @0x14057ada6-ad
     - large+0x290 (tile_type)    -> holder+0xc8  @0x14057adb4-ba
     - large+0x294 (is_purchasable)-> holder+0xcc @0x14057adc1-c8
     - large+0x298 (purchase_cost)-> holder+0xd0 @0x14057adcf-d5
     - large+0x28c (sea_floor_height, float) -> holder+0xc4  **NOT COPIED**
       (no movss store to [r14+0xc4] anywhere in 0x14057abf0; verified against
       the full dump e9_14057abf0.txt).
     The large-tile fields are tiledef tail shifted +0x10 (tiledef is_island
     +0x278 ... purchase_cost +0x288), so +0x28c is exactly tiledef+0x27c
     sea_floor_height (float). The builder path `tile_definition_copy_scalars_
     to_state 0x140572640` DOES copy it (+0x27c -> state+0xc4), so
     placement-created holders are correct; only the activation path drops it.

  2. **No alternate filler for +0xc4 on this path.**
     `large_tile_build_patch_records 0x140570ba0` (called by 57abf0 before the
     scalar copy) touches mission_zones (+0x198) and patch subobjects; it does
     not store to holder+0xc4 (full dump e8_570ba0.txt grep for 0xc4/0x28c:
     none). The ctor `tile_holder_state_construct 0x140572260` sets +0xc4 to
     -6.0f (0xc0c00000). Therefore a holder that enters 57abf0 without a prior
     572640 call keeps +0xc4 = -6.0f after activation even when the tile is
     an island whose authored sea_floor_height differs.

  3. **The stale value reaches clients.**
     Type-67 producer `build_and_queue_tile_island_events 0x140852eb0`
     (session 7/8) copies [holder+0xc4] (dword bit-copy, mov @0x1408536fd)
     into the 20-byte height-point elem+0x10 IFF [holder+0xbc]!=0
     (cmpb @0x140853660, je skip @0x140853667). Since 57abf0 sets +0xbc from
     large+0x288 (island) on this very path, an island holder activated via
     dispatcher case 71 (update_tile_state) with a stale +0xc4 will sync
     h = -6.0f to clients instead of the authored sea_floor_height. Reachable
     for runtime-created island holders (subtype 0/4 created by 57afc0/57b280
     never call 572640, so +0xbc stays 0 until activation sets it from the
     large tile); placement-created holders already have the correct +0xc4 and
     are unaffected (bc simply re-set to the same value).

  4. **Scope of impact.** Only the activation path (dispatcher case 71,
     update_tile_state) is affected; init_tile (case 68) and add_tile (case 69)
     do not copy tail scalars into an existing holder's +0xc4 via this path.
     No crash; the defect is a silent world-state desync on island sea-floor
     height for tiles activated after initial load. Severity depends on how
     often runtime-created island holders are activated (unquantified).

- Proposed fixes (read-only; not applied):
  (a) Add the missing copy in `tile_entry_activate_holder_subtype1 0x14057abf0`,
      immediately after the +0x289->+0xbd store (before +0x290->+0xc8), mirroring
      `tile_definition_copy_scalars_to_state 0x140572640`:
        movss  [rbp+0x28c], xmm0   (large tile sea_floor float)
        movss  xmm0, [r14+0xc4]     (holder)
      Byte-level: insert 4 bytes at ~0x14057adae (after mov %al,0xbd(%r14)
      @0x14057adad) — or, equivalently, add one movss pair; no register
      pressure change (xmm0 is free there; the next instruction reloads eax).
      Expected effect: activated island holders carry the authored sea_floor
      height, so type-67 sync sends the correct h. Risk: low; only changes a
      field that is otherwise -6.0f default on this path. Needs profiling/
      replay verification before applying (network sync path).
  (b) Defensive alternative: make the type-67 producer treat +0xc4 == -6.0f
      (ctor default) on an island holder as "unset" and fall back to the large
      tile's +0x28c, or skip the holder. Less clean; (a) is preferred.

- Exact next steps for the following session:
  1. If pursuing the fix: capture a before/after network trace of a runtime-
     created island tile being activated (case 71) and confirm h changes from
     -6.0 to the authored value; coordinate with G (netcode lane) for replay.
  2. Remaining open in-lane items from session 12 (unchanged, lower priority):
     slot90/92 override bodies (light/water/sign/monitor/doors/wheels/jet/steam)
     to name per-component mesh contribution; host+0x140 Lua damage queue drain;
     entry+0x38 writer; 49bb80 containers; bin format (G) and definition+0x58 (B).
  3. No new symbols/types this session; the next session that names new
     functions should append SYMBOLS-E/TYPES-E per GOAL.md.

## 2026-12-09 01:16 UTC (session 14)
- **FILE-INTEGRITY NOTE (read first):** at this session's start PROGRESS-E.md
  held sessions 1-12 (2623 lines) plus a session-13 entry (registration
  chain, appended ~01:10, file then 2782 lines). At 01:13 a concurrent
  worker-E instance overwrote the file with only its own 86-line session-13
  entry (sea-floor desync, preserved above - valuable, do not delete).
  Sessions 1-12 and the registration session-13 entry are therefore lost
  from this file; no backup was found under /root/stormworks-re or
  /root/PhysicsWorks (bounded search). Their substance survives in
  symbols/SYMBOLS-E.txt, types/TYPES-E.h, and worker-E/ scratch dumps
  (e1-e14_*). A human should restore from session transcripts/check-in
  history if available. This entry is APPENDED; nothing above was edited.
- What I looked at this session: FOCUS.md, ../GOAL.md, PROGRESS-E sessions
  1-13 as they stood at session start (registration session-13's next steps
  1-2 taken up here; the other concurrent session-13's next steps are in
  its entry above). No Ghidra/REA per FOCUS; objdump + python/pefile
  (.pdata bounds, jump-table parse, global float decode) only. New scratch
  in worker-E/: `e15_4b0d50_full.txt`, `e15_4a5a10_main.txt`
  (0x1404a5d79-0x1404a67e2), `e15_4a6d70_main.txt` (twin),
  `e15_4a5a10_dispatch.txt`, `e15_slot80.txt`, `e15_473410_full.txt`.
  Binary SHA-256 verified `d854d69835917fc5...` (full GOAL hash matches).
  SYMBOLS-E/TYPES-E session-14 blocks appended (incl. corrections; last
  line wins).

- Concrete findings:

  1. **Overlap predicate `voxel_neighbor_component_overlap_test
     0x1404b0d50` (2168 B) fully decoded; session-12 arg order CORRECTED.**
     Signature is `(unused_ctx rcx, voxel rdx, comp r8, found r9)`:
     rcx is never read in the callee (at both calls it still holds the
     body+0x3a8 spatial object set for the preceding 0x1404aca40 call,
     @0x1404a6a20/@0x1404a6a41 damaged, @0x1404a7d45/@0x1404a7d6b clean).
     True means "incoming voxel face is hidden by the found neighbour"
     (caller skips emit, @0x1404a6a48 jne 0x1404a6cda).
     - Gate: `found->slot80 (+0x280)` @0x1404b0dd6; zero -> false
       (@0x1404b0dde). Slot80 base impl `0x14032b3d0` returns
       `[[comp+0x58]+0x58]` (re-dumped `e15_slot80.txt`), so culling
       requires found definition+0x58 != 0.
     - Int stage: voxel pos ints and comp+0x30 3x3 int matrix transform
       both the voxel centre (cached @rsp+0x20/0x48/0x30) and its
       face direction ([voxel+0xc] 0..5 -> unit vectors via table
       @0x1404b14d8: entries at 0x1404b0eed/0ec6/0ecd/0ed4/0edb/0ee4
       giving (ecx,edx,ebp) unit triples, default = case0).
       Loop over found voxels (slot36 result+0x2e8 else
       [found+0x58]+0x48 @0x1404b0f40-0f58; div-modulo probe
       @0x1404b0f72): found voxel's own direction ([elem+0xc], table
       @0x1404b1538) is used only when its type field [elem+0x38] is
       outside 6..66 or in 9..20 (byte map @0x1404b14f8 -> jt
       @0x1404b14f0); types {6,7,8,21..66} are skipped outright
       (continue @0x1404b10fb).
       Require dot(found_dir_world, voxel_dir_world) == -1
       (@0x1404b1056 `cmp $-1`) AND centre-offset dot == 1
       (@0x1404b10df) AND squared centre distance == 1
       (@0x1404b10e4-0x1404b10f6 `cmp %ecx,%r8d`, ecx==1 just checked):
       i.e. an exactly adjacent, anti-parallel neighbour voxel face.
     - Type dispatch @0x1404b1102 on incoming [voxel+0x38] (0..0x42,
       byte map @0x1404b1564, jt @0x1404b1550):
       type 0 -> true; types {1,4,5} -> true iff found_type in {1,4,5}
       (@0x1404b112f); type 3 -> true iff found_type in {1,3,4,5}
       (@0x1404b14b2 sub-chain); types {2,9..20} -> found {1,4,5} true,
       found {2,9..20} float sub-test, else false (byte map
       @0x1404b15b4 index found_type-1, jt @0x1404b15a8 =
       [true @0x1404b14ce, float @0x1404b11cb, false @0x1404b1146]);
       types {6,7,8,21..66} -> false (never cull). Field+0x38 identity
       is unproven (range 0..66 matches factory ids exactly; no writer
       traced) - see TYPES-E s14.
     - Float sub-test @0x1404b11cb-0x1404b14ad: builds both comps'
       float matrices via `0x14017a9a0` (@0x1404b1230/@0x1404b12de),
       positions = comp voxel ints *0.25f (0x140bb403c). Outer loop over
       incoming voxel verts (container @voxel+0x58, 28 B stride,
       div-modulo probe @0x1404b130e), inner over found voxel verts
       (probe @0x1404b13ca): transformed-point dist^2 vs epsilon
       1e-6f (global 0x140bb3ce0, bytes bd378635) via
       `comiss` @0x1404b1488; below epsilon breaks inner loop and
       advances outer (@0x1404b1495); inner exhaustion -> false
       (@0x1404b13b2 je 0x1404b1146); outer exhaustion -> true
       (@0x1404b12f7 je 0x1404b14ce). Semantics: true iff EVERY
       incoming vert coincides with SOME found vert (found verts may be
       reused as matches; zero-vert incoming voxel is vacuously true).

  2. **Main emit path decoded: sign-only, pair0-only, 81-cell quad grid.**
     Reachability: path taken only when slot28 (+0xe0) result is
     non-null AND bl==1 (vox dir 2, or 3 if [def+0x40]&2)
     @0x1404a5d99-0x1404a5daa; slot28 census (session 12) gives
     return-this only for sign, so this is the sign component's
     textured-plane generator, not a general voxel path.
     - Grid: r12 x r14 both 0..8 (`cmp $9` @0x1404a6792/@0x1404a67aa),
       cell index = r12+9*r14 (@0x1404a615a `lea (%r12,%r14,8)` + add).
     - Indices (pair0 idx0 @extract+0x48): 6 appends per cell, each a
       div-modulo slot store with grow `0x1408ed3d0` when size==cap.
       Parsed store offsets: if [def+0x7f0]!=0 order [0,1,2,2,3,0]
       (branch @0x1404a5e14); if ==0 order [0,2,1,2,0,3] - exactly the
       same two triangles with winding reversed (branch @0x1404a5f89).
       Vert-overflow check `[verts0_size+4] < 0xffff` else new 0x90
       elem via 0x1408bd480 (@0x1404a5de0-0x1404a5df0). Only idx0 is
       written here.
     - Verts (pair0 verts0 @extract+0x00): 4 appends per cell via grow
       `0x1408e96e0` (@0x1404a6245/6395/64f5/6657), each 28 B with
       pre-zeroed slots and dword -1 @+0xc overwritten by ebx.
       Local coords: (float)r12 * (1/36) (global 0x140bb3e6c =
       0.0277778) and (float)r14 * (1/36), corner offsets +-0.125
       (0x140bb3f80) and +1/36 steps per corner, transformed by the
       comp float matrix (stack locals @rbp-0x40..-0x8). Axis signs
       from [def+0x40] bits 0/1/2 -> +-1.0f floats
       @0x1404a616f-0x1404a61b2. Vert byte @+0xc = ebx = dword at
       `[[slot28_result+0x1b8] + cell*4]` (@0x1404a6154 second slot28
       call, @0x1404a6161-6168) - sign object's per-cell int table.
       Normal @+0x10/0x14/0x18 computed once per cell (sign-flipped
       matrix rows @0x1404a61ba-0x1404a6224), shared by all 4 verts.
     - Clean twin `0x1404a6d70` main path is call-identical (18 calls,
       same order: slot28 x2, 8bd480 x1, 8ed3d0 x12, 8e96e0 x4;
       `cmp $9` bounds @0x1404a7acf/@0x1404a7adf).
     - Pair1/pair2 are NOT written by main or alt emit (both pair0):
       they come from the second pass slot66 definition-mesh append
       (0x140323270 -> 0x1402cde20 into def+0x3a0/+0x440 subobjects,
       session 12) and microprocessor/composite slot66 overrides.
       Installer `0x140473410` re-verified (`e15_473410_full.txt`):
       pair0 sizes ([extract+0x10] verts0 AND [+0x58] idx0) are a hard
       gate for the whole install (@0x140473434-444); pair1
       ([+0x28]&[+0x70] -> holder +0x10) and pair2 ([+0x40]&[+0x88] ->
       holder +0x20) install independently. So an extract elem whose
       pair0 is empty drops pair1/pair2 content too - shape noted,
       reachability (slot66-only elems) unproven.

  3. Session-13 (registration) spot-check: calls at @0x1404bc6c9
     (slot84), @0x1404bc6fa (->4ac270), slot7 twice
     @0x1404ac2ec/@0x1404ac2ff with containers body+0x3f0/+0x408/+0x420,
     block slot65 branch [t+0x450]/[t+0x3b0] @0x14033dc8b/0x14033dc92,
     microprocessor slot65 clamps @0x1403960e0-0x140396100 all match
     SYMBOLS-E session-13 lines. No corrections needed there.

- Proposed fixes: none applied (read-only; no patch proposed).
  Perf/correctness observations for a human / B lane:
  (a) Overlap-test cost: per incoming voxel face with a spatial-
    neighbour hit, stage E scans found voxels with a `divl` probe each
    (@0x1404b0f72), and the float group additionally does
    O(verts_in x verts_found) transformed comparisons with two `divl`
    probes per pair (@0x1404b130e/@0x1404b13ca) plus two 0x14017a9a0
    matrix builds - all inside the alt emit path that runs for every
    voxel of every spatially-queried component (the session-11/12
    box-test over-emission makes this worse: every voxel reaches
    dispatch). Profiling target on vehicle load/rebuild hitches; no
    change proposed without counts.
  (b) Culling coverage shape: incoming types {6,7,8,21..66} never cull
    and found types {6,7,8,21..66} are never tested, so if field+0x38
    is the factory class id, internal faces between most component
    classes always emit (drawn hidden geometry). An intentional
    per-type matrix is plausible (the switch is elaborate); flagged
    for a human to confirm the field identity before calling it waste.
  (c) Float sub-test reuses found verts (no consumption marking) and is
    vacuously true for zero-vert incoming voxels - correct only if
    coincidence of every incoming vert is the intended criterion.

- Exact next steps for the following session:
  1. Field+0x38 writers: find who fills voxel-face objects in the
     definition loader (def+0x48 / slot36 containers) - store census
     for disp +0x38 on voxel objects in 0x1403xxxx-0x1404xxxxx
     definition code, or dump def+0x48 container construction.
     Naming this field settles observation (b) and the type matrix.
  2. Host+0x140 Lua damage queue drain (still open since session 10):
     world-tick callees of 0x14086a4c0 beyond 851de0/855e20/85f6a0/
     5891f0; per-vehicle elem+0x148 queue in fn 0x14072ec10.
  3. Slot92 (+0x2e0) override bodies: find E-lane call sites of
     *0x2e0, or hand door/wheel/jet/steam overrides to B.
  4. 49bb80 containers body+0x12c0/+0x650/+0x680/+0xf70/+0x1330 elem
     layouts via constructors (B lane); 4a50f0 remaining 4 call sites.
  5. Pair1/pair2 destination inside 0x1402cde20 (slot66 append target
     container offsets in the 0x90 extract) - determines whether the
     pair0 hard gate in 473410 can drop slot66-only content.
  6. Bin format (0x140919a10) and definition+0x58: still open, G/B lanes.
     Also: restore PROGRESS-E sessions 1-12 + registration session-13
     from transcripts/check-in history (see file-integrity note above);
     stop concurrent worker-E instances overwriting each other's file.
## 2026-12-09 01:25 UTC (session 15)

- What I looked at this session: FOCUS.md, ../GOAL.md, PROGRESS-E sessions 13-14 (session 14's
  next steps 1 and 5 taken up). No Ghidra/REA per FOCUS; objdump + python/pefile (.pdata
  bounds) only. New scratch in worker-E/: `e16_2cde20.txt`, `e16_2cea60_full.txt`. Binary
  SHA-256 prefix re-verified `d854d69835917fc5`. SYMBOLS-E/TYPES-E not appended (helper
  0x1402cea60 has no stable public name beyond the existing slot66 chain; no new
  function entry added this session).

- Concrete findings:

  1. **Definition-side mesh append helper decoded (`0x1402cde20` -> `0x1402cea60`).**
     `definition_append_component_mesh 0x140323270` (slot66 base, 43 B forwarder) calls
     `0x1402cde20(rcx=def, rdx=comp, r8=arg2, r9b=arg3, stack: ebx/edi/esi ints)`
     which issues three back-to-back calls to `0x1402cea60` with destination/source
     offset pairs (rbp+0x48 / r14+0x40), (rbp+0x60 / r14+0x58), (rbp+0x78 / r14+0x70)
     and the same ebx/edi/esi stack args. `0x1402cea60` (228 B + fragments) appends
     28-byte verts {float x,y,z @+0/+4/+8, dword -1 @+0xc overwritten by a colour index,
     normal xyz @+0x10/+0x14/+0x18} into a 0x1c-stride container (grow 0x1408e96e0),
     transforming source positions by a 4x3-ish matrix in r11 (comp+0x30-ish) and
     deriving normals from a per-vertex normal table at r9+rcx*0x1c (indices via
     movzwl at rdx+rdi*2, 0x1c stride). Per-vertex colour index comes from three
     cascading "nearest to 0x7d/0x9b/0x37" tests on the source byte at +0xc/+0xd/+0xe
     (abs-diff <= 3 gates), falling back to the raw source dword at +0xc. The three
     destination containers are therefore three independent mesh subobjects on the
     definition (def+0x3a0/+0x440 family), NOT the holder-side pair0/1/2
     containers - so this helper does not settle the pair1/pair2 destination question
     raised in session 14 (the holder-side install in `0x140473410` remains the
     authoritative pair0/1/2 owner). It does confirm that slot66 produces up to three
     mesh subobjects per component definition, which is consistent with the
     three-pair extract layout consumed by `0x140473410`.

  2. Negative results (do not re-trace): 0x1402cea60 is a def-side append with no
     holder-side container writes; field+0x38 identity and host+0x140 queue drain
     remain open (no new evidence this session).

- Proposed fixes: none applied (read-only; no patch proposed).

- Exact next steps for the following session:
  1. Field+0x38 writers: find who fills voxel-face objects in the definition
     loader (def+0x48 / slot36 containers) - store census for disp +0x38 on voxel
     objects in 0x1403xxxx-0x1404xxxxx definition code, or dump def+0x48 container
     construction. Naming this field settles observation (b) in session 14 and the
     type matrix.
  2. Host+0x140 Lua damage queue drain (still open since session 10): world-tick
     callees of 0x14086a4c0 beyond 851de0/855e20/85f6a0/5891f0; per-vehicle
     elem+0x148 queue in fn 0x14072ec10.
  3. Slot92 (+0x2e0) override bodies: find E-lane call sites of *0x2e0, or hand
     door/wheel/jet/steam overrides to B.
  4. 49bb80 containers body+0x12c0/+0x650/+0x680/+0xf70/+0x1330 elem layouts
     via constructors (B lane); 4a50f0 remaining 4 call sites.
  5. Restore sessions 1-12 of PROGRESS-E from transcripts/check-in history if
     available (file-integrity note, session 14); stop concurrent worker-E
     instances from overwriting the file.
  6. Bin format (0x140919a10) and definition+0x58: still open, G/B lanes.

## 2026-12-09 01:18 UTC (session 16; concurrent with session 15 above - read it first)

- File-integrity note: a second worker-E instance ran in parallel and
  appended session 15 at 01:25, using the same scratch filenames
  (e16_2cde20.txt, e16_2cea60_full.txt - objdump output is deterministic,
  so contents coincide). This entry is APPENDED after it; nothing above
  was edited. Where this entry disagrees with session 15, evidence
  addresses are given so a human can adjudicate.
- What I looked at this session: FOCUS.md, ../GOAL.md, PROGRESS-E
  sessions 13-15 (15 read after the fact), SYMBOLS-E/TYPES-E tails,
  CONFLICTS.md (no E-lane voxel conflicts requiring action), worker-J
  surface130 findings (SYMBOLS-J lines 73, 89-91, 101, 141-142).
  Executed session-14 next steps 1 and 5 with objdump/python-pefile
  only (no Ghidra/REA per FOCUS). New scratch in worker-E/:
  e16_bounds.py, e16_next.py, e16_str.py, e16_scan38.py, e16_scan38_out.txt,
  e16_range.txt (objdump 0x1402b0000-0x1404e0000; VA digit trap noted:
  0x1402b0000 not 0x1402b000), e16_178570.txt, e16_2f8b30.txt (plus the
  shared e16_2cde20.txt / e16_2cea60_full.txt). Binary SHA-256
  re-verified d854d69835917fc538e1a47216679729d26550ac96f94fead69109d8480c86e0.
  SYMBOLS-E/TYPES-E session-15 blocks appended (concurrent session 15
  appended none); incl. DIRECTION CORRECTION for 0x140323270.

- Concrete findings:

  1. **Slot66 append chain decoded; direction is DEFINITION -> EXTRACT
     (corrects session 15 item 1 and SYMBOLS-E s13 line for 323270).**
     Base slot66 `c_scene_vehicle_component_base::append_definition_mesh
     0x14033a2d0` (43B) forwards: rcx=[comp+0x58] def, r9d=[comp+0x60],
     stack arg5=[comp+0x64], arg6=[comp+0x68], arg7 byte=orig flag
     (@0x14033a2e0-ec, call @0x14033a2f1). `definition_append_component_mesh
     0x140323270` selects subobj at [def]+0x440 iff flag byte!=0
     (@0x140323291) AND [def+0x2ac]==0 (@0x1403232a4; +0x2ac is the
     definition type per J xml_read_int_type), else [def]+0x3a0
     (@0x1403232d3/@0x140323313); builds combined matrix via
     `0x140178570`(&local, comp_matrix, def+0x7b0 block, [def+0x7f0] byte)
     (@0x1403232c6 - 4-iteration 4x4 product loop, e16_178570.txt); calls
     `definition_mesh_append_pairs_to_extract 0x1402cde20` @0x140323337.
     Register-level proof of direction in 0x1402cea60: verts grow
     0x1408e96e0 called with rcx=rbp (extract verts hdr, stack arg9)
     @0x1402ceb58, new vert slot from [rbp+0] buckets @0x1402ceb85;
     idx grow 0x1408ed3d0 with rcx=rbx (extract idx hdr, arg10)
     @0x1402ceda4; sources are [r15+0x18] vert array @0x1402ceb91,
     [r15+8] u16 array @0x1402ceb95, group records in [rdx+0] buckets
     (rdx=subobj+pair hdr). Session 15 mistook those source arrays for
     destinations; its "does not settle pair1/pair2" conclusion is
     superseded by item 2.

  2. **0x1402cde20 (228B) = three pair appends, one per extract pair.**
     Calls `0x1402cea60` x3 (@0x1402cde7e/deaf/dee0): dest groups hdr =
     subobj+0x40/+0x58/+0x70 (lea @0x1402cde5a/de99/deca); source headers
     passed on stack = extract (+0x00 verts0,+0x48 idx0) /
     (+0x18 verts1,+0x60 idx1) / (+0x30 verts2,+0x78 idx2)
     (lea @0x1402cde45/de83/de90/deb4/dec1); matrix=&combined local,
     r9b=[def+0x7f0] flip byte, stack arg5/6/7 = comp+0x60/64/68.
     Session-14 next-step-5 ANSWER: extract pair1/pair2 are filled ONLY
     here (builder main/alt emit write pair0 only, s14). All three pairs
     read the SAME def arrays (subobj+0x08 idx, +0x18 verts); pairs
     differ only in group lists at +0x40/+0x58/+0x70. Installer 473410's
     pair0 hard gate can therefore drop slot66-only pair1/pair2 content
     IF an extract has empty pair0 with non-empty pair1/2 groups -
     reachability still unproven (builder emits pair0 for every in-box
     voxel; needs a definition with empty +0x40 groups but non-empty
     +0x58/+0x70, or fully overlap-culled pair0 emit).

  3. **0x1402cea60 per-pair append (84B head + body @0x1402ceab4-0x1402cee95).**
     - Head gate: group count [groups_hdr+0x10]==0 -> whole pair skipped
       (`cmp %r8d(0),0x10(%rdx); jbe exit` @0x1402ceaaa).
     - Per 56B group record (stride imul $0x38 @0x1402ceb0b): u16
       idx_start@+0 (@0x1402ceb15), u16 idx_count@+2 (@0x1402ceb0f);
       count 0 -> next group. Vert idx = u16 in [[subobj+0x08]+(start+k)*2]
       (@0x1402ceba8), bounded by [subobj+0x10] vert_count (@0x1402ceb34).
     - Src vert = 28B elem of [subobj+0x18] array (@0x1402ceb91); pos
       @+0/4/8 and normal @+0x10/14/18 transformed by combined 4x4,
       appended to extract verts hdr (grow @0x1402ceb58) - i.e. verts are
       RE-EMITTED per pair, duplicated across pairs.
     - New vert tag @+0xc: src vert bytes +0xc/+0xd/+0xe pattern-matched
       (centres 0xff/0x9b/0x37, 0x7d, +-3 windows, +0xe<3 @0x1402cecdc-
       0x1402ced73); matches substitute comp voxel ints +0x60/+0x64/+0x68
       (loads @0x1402ced0e/ced40/ced6d), else src tag copied (@0x1402ced73).
       (Session 15 called this a colour index; the substituted values are
       the forwarded comp ints on the stack - colour vs voxel-int meaning
       of the tag field itself remains open.)
     - Index appended (grow 0x1408ed3d0): default start+k+base_size
       (r12=[verts_hdr+0x10] at group start @0x1402ceaf9); if def+0x7f0
       flag !=0 (@0x1402ced7c): reversed min(vert_count,count)-k-1+base
       (@0x1402cedd7-ed).

  4. **Voxel-face +0x38 identity SOLVED: it is the surface `shape` int**
     (session-14 next step 1). def+0x48 elems are 0x130 surface130
     objects (worker-J). Verified personally in `surface130_from_xml
     0x1402f8b30` (390B, e16_2f8b30.txt): lea 0x38(%rsi) @0x1402f8c6b ->
     xml_read_int_shape 0x140940390 @0x1402f8c75, tag string "shape" at
     0x140b6316c (bytes verified via pefile, e16_str.py). Siblings
     verified the same way: +0x00 "position" int3 (@0x1402f8c3d call
     0x140191910, tag 0x140b87550), +0x0c "orientation" (call 0x1408f3920
     @0x1402f8c57, tag 0x140b62778 - the s12 "face_dir 0..5"), +0x10
     "rotation" (0x140940150), +0x3c "trans_type" (0x1409405d0, tag
     0x140b63160). Shape indexes geometry templates: subobj builders
     0x1402cfcb0 / 0x1402d50d0 load 0x140cf4210+shape*0x70 and store
     shape at subobj+0x70 (J, SYMBOLS-J lines 141-142).
     Shipped-data corroboration: rom/data/definitions/*.xml shape=
     values are 0..41,43..58,63..66 (29509x 0, 23475x 1, 1155x 6) -
     exactly the overlap test's 0..0x42 range. 01_block.xml: 6 surfaces
     orientations 0..5 shape=1; 02_wedge.xml shapes 1/2/6.
     So the s14 range "coincidence" with factory ids is explained:
     BOTH the factory switch and the shape template table span 0..66,
     but +0x38 is shape. Overlap matrix reinterpretation: shape 0
     always culls; shapes {6,7,8,21..66} never cull = non-grid-aligned
     face geometries (wedges/pyramids/etc.), NOT "most component
     classes always emit" (s14 observation (b) resolved - no wasted
     hidden-geometry bug implied). Caveat: identity proven for
     def+0x48 elems; microprocessor slot36 container at comp+0x2e8
     elems unverified (may differ).
     Dead end logged: fn 0x1402f5860 (0x70 allocs) also writes +0x38
     but that is an index-container size in a different struct (verts
     hdr @+0x10, idx hdr @+0x28) - not the voxel-face writer.
     Full-range +0x38 store census: e16_scan38_out.txt (707 lines).

- Proposed fixes: none applied (read-only; no patch proposed).
  Perf note (no change proposed without counts): slot66 re-transforms
  and re-appends the same definition verts once per non-empty pair
  (up to 3x duplication into extract pairs) inside 0x1402cea60, on top
  of the builder's own pair0 emit - worth profiling on vehicle
  load/rebuild if hitches correlate with pair1/pair2-heavy definitions.

- Exact next steps for the following session:
  1. Microprocessor slot36 (+0x2e8) container elem layout: dump its
     builder (micro slot66 override 0x140396160 / grid builder) and
     confirm whether its +0x38 is also shape or a grid-specific field
     (the overlap switch reads it identically).
  2. def subobj 56B group record rest fields (+0x04..+0x37): readers
     beyond idx_start/count in 0x1402cea60 body (only +0/+2 read there);
     check 0x1402cfcb0 template-load path (J lane) for writers.
  3. Host+0x140 Lua damage queue drain (still open since session 10):
     world-tick callees of 0x14086a4c0 beyond 851de0/855e20/85f6a0/
     5891f0; per-vehicle elem+0x148 queue in fn 0x14072ec10.
  4. Slot92 (+0x2e0) override bodies: find E-lane call sites of
     *0x2e0, or hand door/wheel/jet/steam overrides to B.
  5. 49bb80 containers body+0x12c0/+0x650/+0x680/+0xf70/+0x1330 elem
     layouts via constructors (B lane); 4a50f0 remaining 4 call sites.
  6. Bin format (0x140919a10) and definition+0x58: still open, G/B lanes.
     Also: restore PROGRESS-E sessions 1-12 + registration session-13
     from transcripts/check-in history (see file-integrity note above);
     stop concurrent worker-E instances overwriting each other's file.

## 2026-12-09 01:22 UTC (session 17)

- What I looked at this session: FOCUS.md, ../GOAL.md, PROGRESS-E sessions
  13-16, SYMBOLS-E/TYPES-E tails. Took session-16 next step 1 (microprocessor
  slot36 +0x2e8 container elem layout / is its +0x38 also shape?). No
  Ghidra/REA per FOCUS; objdump + python/pefile (.pdata bounds, vtable census,
  byte-table parse, alloc-site scan) only. New scratch in worker-E/:
  e17_bounds.py, e17_microvt.py/.txt, e17_retthis.txt, e17_396160.txt,
  e17_micro_region.txt (0x140394800-0x140398b70), e17_micro_ctor.txt,
  e17_179da0.txt, e17_398b70.txt, e17_396590.txt, e17_396aa0.txt,
  e17_397860.txt, e17_397d70.txt, e17_395660.txt, e17_395ea0_396160.txt,
  e17_394840.txt, e17_394eb0.txt, e17_38fcf0.txt, e17_38fregion.txt,
  e17_392480.txt, e17_392640.txt, e17_392100.txt, e17_3923e0.txt,
  e17_2f8cc0.txt, e17_2ce190.txt. Binary SHA-256 re-verified
  d854d69835917fc538e1a47216679729d26550ac96f94fead69109d8480c86e0.
  SYMBOLS-E/TYPES-E session-17 blocks appended.

- Concrete findings:

  1. **Slot36 (+0x120) census re-verified; microprocessor is the ONLY
     non-null case.** From e13_slotscan_out.txt (65 factory vtables): slot36
     = return_null_stub 0x14008fcf0 for 64 classes, and 0x1400cb690
     (return-this: `mov %rcx,%rax; ret` @0x1400cb690-93, e17_retthis.txt)
     for microprocessor (id37) only. It is the same stub as sign slot28 and
     force_emitter slot11. Extract builders therefore use container at
     comp+0x2e8 (`lea 0x2e8(%rax),%r8` @0x1404a5ca2) ONLY for microprocessor;
     every other class falls back to def+0x48. This strengthens session-16's
     caveat resolution below: the +0x2e8 elems go through the identical
     builder/overlap code as def+0x48 elems, with no special-casing.

  2. **Container lives in a 0x210-byte grid subobject at comp+0x148.**
     Microprocessor ctor `0x140461230` (299B) calls base ctor 0x14033d820,
     sets vt 0x140b90a28, calls subobject ctor `0x14038fcf0(comp+0x148)`
     @0x140461254, then zeroes ten containers at comp+0x358 step 0x18.
     Subobject ctor (427B, e17_38fcf0.txt): dims +0x40/+0x44 init 2/2
     @0x14038fd92/99 (= comp+0x188/0x18c, the slot65 clamp inputs);
     strings "Microcontroller" (+0x20 len 0xf, buf 0x140ba6a30) and
     "No description set." (+0x30 len 0x13, buf 0x140ba7640); 16-int
     identity array at +0x60/+0x68; container zeroed at +0x48 (placed
     records, comp+0x190); containers A (+0x1a0 = comp+0x2e8)
     @0x14038fddc and B (+0x1b8 = comp+0x300) @0x14038fdf2. Note micro
     slot80 `0x140395fe0` returns [comp+0x2f8] = container A size field
     (+0x1a0+0x10) - so the overlap-test slot80 gate for microprocessor is
     "generated surface count != 0", not a definition field.

  3. **WRITER FOUND; +0x38 IS SHAPE for microprocessor elems (session-16
     next step 1 answered YES).** `microprocessor_grid_build_surface_
     containers 0x140392640` (1175B, rcx=subobject): clears A and B via
     0x1408cb370, then loops outer x in [0,W=[sub+0x40]) and inner y in
     [0,H=[sub+0x44]). Per cell it allocates 0x130 elems (0x14095ca68),
     constructs them with surface130 ctor 0x1402f8930, stores pos int3 at
     +0, orientation at +0xc, and shape at +0x38 as immediates, then calls
     matrix builder 0x1402fa0c0(elem, [elem+0x10] rotation, orientation,
     &elem+0x14) - the identical construction sequence as the XML loader
     path (surface130_from_xml 0x1402f8b30). Appended via inline hash-ring
     append (grow 0x1408e2260 when size==cap, div-modulo slot store):
     - A: shape=1 @0x140392709, orient=3, pos=(x,0,y)
     - A: shape=0 @0x14039278c, orient=2, pos=(x,0,y)
     - B: shape=1 @0x14039280f, orient=3, pos=(x,0,y) (duplicate of A#1)
     Then two boundary loops append to A only, all shape=0:
     - W-loop (y=0/H-1 edges): orient=5 pos=(x,0,0) @0x1403928eb,
       orient=4 pos=(x,0,H-1) @0x140392973
     - H-loop (x=0/W-1 edges): orient=1 pos=(0,0,y) @0x140392a19,
       orient=0 pos=(W-1,0,y) @0x140392aa1
     Counts: A = 2WH+2W+2H, B = WH (default 2x2: A=16, B=4). Only shape
     values 0/1 are ever generated, so microprocessor surfaces always fall
     in the overlap test's cullable groups (shape1: {1,4,5} group if
     incoming, shape0: always culls) - there is no microprocessor-specific
     shape semantics. Sole E8 caller is 0x1403921e2 in the refresh chain
     0x140394eb0 (called from micro slot76 write_data @0x1403956b1), so the
     containers are rebuilt on data exchange (load/dims change), after
     0x140391620 clears the sub+0x48 placed-record container and before
     0x1403923e0's flip-bit axis refresh.

  4. **Shape predicate decoded: `surface130_shape_is_grid_aligned
     0x1402f8cc0`.** movslq [elem+0x38]; >0x43 -> false; else byte map at
     0x1402f8cf4 (68 entries, parsed) + jump table at 0x1402f8cec returns
     al=1 exactly for shapes {0..5, 9..20, 67} and al=0 for {6,7,8,21..66}.
     This is precisely the overlap test's "grid-aligned/cullable" grouping
     (session 14), now with a name: shapes 6,7,8,21..66 are the
     non-grid-aligned template geometries. Microprocessor search slots
     (below) apply this predicate to A/B elems exactly as base helpers
     (@0x14032b033/1c3/360) apply it to definition surfaces.

  5. **Microprocessor search slots over A/B (new names).** Slot77
     `0x1403959b0` and slot79 `0x140395b50` linear-probe container A
     (divl slot @0x140395ac7 / @0x140395c85): skip elems failing the shape
     predicate (@0x140395adb / @0x140395c8e), match elem pos int3 against
     the query triple and elem+0xc against a face code computed from the
     direction argument (0..5 switch @0x1403959cb / @0x140395b6c through
     the comp+0x30 int matrix, producing codes 1,2,4,5 and -1-relative
     offsets); return elem or null. Slot78 `0x140395d00` is the same
     search over container B (size@[comp+0x310] @0x140395e01). Consequence:
     because the writer only emits shapes {0,1} (both predicate-true), the
     predicate never rejects a microprocessor elem - it is a no-op filter
     on this path, only relevant for definition surfaces with exotic
     shapes. Slot79's extra r9 argument is saved but unused in the decoded
     body; slot77 vs slot79 distinction undecoded.

  6. **Adjacent microprocessor slots decoded (supporting).**
     Slot81/82 (`0x140395ff0`/`0x140396050`) compute voxel min/max int3 from
     W/H and definition flip byte [def+0x40] bits 0/2 (sign selection, then
     clamp <=0 for min (@0x140396037) / >=0 for max (cmovs @0x140396097)),
     y always 0 - consistent with the generated slab being 1 voxel thick
     in local Y (all generated pos y=0, orientations 0..5 are its faces).
     Slot83 (`0x1403960b0`) returns (float)(W*H). Slot87
     (`0x140396590`, 1282B) is the slot66 twin for a second destination
     list: same 397d70 placement lists and same five def templates
     (+0x1430..+0x16b0 step 0xa0) but appended via sibling helper
     0x1402ce190 (310B) into [arg3+8], plus a sixth list whose records are
     copied into freshly allocated nodes (ints @+0x110/114/118, byte
     +0x11d=1, word +0x11f=0x0101 @0x1403969e0-a08) - structurally a
     physics/second-mesh append; exact destination semantics left to B.
     `0x140397d70` (3583B) builds the six {ptr,count} placement-matrix
     lists (0x80B double-matrix records) shared by slot66/slot87; its
     internal categorization was not decoded this session. Cleanup
     `0x140398b70` frees all six bucket arrays. `0x140179da0` is a plain
     16-double->float matrix converter used per record by slot66.

- Proposed fixes (read-only; not applied):
  (a) DEFENSIVE (reachability unverified): the writer loops on raw stored
      dims [sub+0x40]/[sub+0x44] with no clamp, while slot65
      (`0x1403960d0`) clamps both to 1..32 for its vert-count formula and
      slot81/82 use raw dims. If a crafted/legacy save or editor path can
      store dims >32 (the exchange-side clamp inside the 0x14090cee0 chain
      was not verified this session), slot65's count would understate the
      slot66/slot87 appends and the writer would allocate 2WH+2W+2H
      surface objects unboundedly. Suggested fix for a human: clamp W/H to
      1..32 at the top of `0x140392640` (mirroring slot65's immediates
      1/0x20 @0x1403960e0/e9) or in `0x140394eb0` before the rebuild call.
      Do not apply without first confirming whether the data-exchange path
      already clamps - if it does, this is a no-op.
  (b) Perf observation (no change proposed without counts): every slot76
      exchange runs the full rebuild - destroy all A/B elems plus
      2WH+2W+2H new surface130 allocations each followed by a 0x1402fa0c0
      matrix/subobj build. At the 32x32 design max that is 2176 elems per
      rebuild. If slot76 is exercised per save/load only this is minor;
      worth profiling if vehicle load with many microprocessors hitches.

- Exact next steps for the following session:
  1. Decode `0x140397d70` category classification (which of the 6 lists is
     corners/edges/interior/centre, matching slot65's formula grouping)
     and the refresh helper `0x140392540` (axis rebuild on flip change,
     called by 0x1403923e0); find writers of the sub+0x48 placed-record
     container (search 0x140392480; cleared by 0x140391620).
  2. Container B purpose: find external callers of slot78 (0x140395d00)
     beyond the search itself - B duplicates A's orient-3/shape-1 faces,
     suggesting a second consumer (physics query?). Check B-lane (B) for
     slot78 call sites.
  3. Verify/refute proposed fix (a): trace dims through the slot76 exchange
     chain (0x14090cee0 fragments + 0x1409059d0 field helpers) for a clamp.
  4. Still open from session 16: host+0x140 Lua damage queue drain;
     slot89/90 remaining override bodies (hand heavy ones to B);
     49bb80 containers (B lane); 4a50f0 remaining call sites; bin format
     (G) and definition+0x58 (B).
  5. Session-13 sea-floor fix coordination with G unchanged. Restore
     PROGRESS-E sessions 1-12 + registration session-13 if transcripts
     surface; keep appending (do not overwrite) - this entry was appended
     after sessions 13-16 without edits above.

## 2026-12-09 01:26 UTC (session 18)

- What I looked at this session: FOCUS.md, ../GOAL.md, PROGRESS-E sessions
  13-17, SYMBOLS-E/TYPES-E tails. Took session-17 next steps 1 and 3:
  decode 0x140392540 flip helper + 0x1403923e0, find writers of the
  sub+0x48 placed-record container, and verify/refute proposed fix (a)
  (unclamped grid dims). No Ghidra/REA per FOCUS; objdump + python
  (.pdata bounds, E8 caller census, string decode) only. New scratch in
  worker-E/: e18_bounds.py/.txt(out), e18_391620.txt, e18_3916f0.txt,
  e18_3900d0.txt, e18_90c940.txt, e18_372eb0.txt, e18_909310.txt,
  e18_2e4360.txt, e18_8caf70.txt, e18_90cee0.txt/_ext.txt, e18_90c000.txt,
  e18_609250.txt, e18_7c8c00.txt, e18_394840.txt. Binary SHA-256
  re-verified d854d69835917fc5... (full GOAL hash matches, checked s17
  session start; unchanged file this session). SYMBOLS-E/TYPES-E
  session-18 blocks appended (incl. name correction for 0x140392480;
  last line wins). Session interrupted once by server restart; resumed
  without repeating completed dumps (slot120 vtable qword re-verified
  via objdump -s: vt 0x140b90a28+0x3c0 = 0x140394840).

- Concrete findings:

  1. **Flip helper decoded: `microprocessor_grid_apply_flip_signs
     0x140392540` (256B) + `..._flip_surfaces 0x140392ae0` (736B).**
     392540(rcx=sub, dl/r8b/r9b axis bytes): sign per axis =
     (arg^1)*2-1 i.e. arg=1 -> -1, arg=0 -> +1 (`lea -1(,%rax,2)`
     @0x14039255c/56a/578). Loop1 multiplies pos int3 @+0/+4/+8 of
     every 0x3c cell record in container sub+0x1d0 (size@+0x1e0)
     @0x1403925bb-cf. Loop2 multiplies triple @+0x20/24/28 of every
     0x40 placed-copy record in container sub+0x188 (size@+0x198)
     @0x140392605-61e. Then calls 392ae0(sub, &sign_triple):
     copies surface130 POINTERS from containers A (sub+0x1a0) and
     B (sub+0x1b8) into a temp hash ring, then per elem multiplies
     pos int3 by the signs (@0x140392c36-4f), remaps orientation
     @+0xc via jump table @0x140392da8 (dwords parsed: old 0..5 ->
     axis vectors (1,0,0),(-1,0,0),(0,1,0),(0,-1,0),(0,0,1),(0,0,-1)
     @0x140392c68-c9d; scaled by signs; dominant-axis pick
     @0x140392cb6-cf6: X+->0 X-->1 Y+->2 Y-->3 Z+->4 Z-->5), recomputes
     rotation @+0x10 via 0x140327630(sign_triple, [elem+0x10],
     [elem+0x38] shape) @0x140392d15 + mod-4 fixup @0x140392d1a-51,
     rebuilds matrix via 0x1402fa0c0 @0x140392d5b.
     Caller 3923e0 (160B): compares stored byte sub+0x1e8 against new
     def flip byte per bit (bit0 xor @0x140392425 -> 392540 dl=1;
     bit1 diff @0x140392436-446 -> r8b=1; bit2 diff @0x14039244b-45b
     -> r9b=1), then stores the NEW byte (edi=movzbl %dl @0x14039241f,
     stored @0x14039246a) - NOT the xor delta (that lives only in al).
     No bug there. 3921c0 tail instead applies the STORED byte bits
     directly after a rebuild (fresh unflipped geometry).

  2. **Rebuild pipeline decoded: `..._rebuild_surfaces_cells_and_placed
     0x1403921c0` (body to 0x1403923d4).** Order: (i) 0x140392640
     rebuild surfaces A/B; (ii) clear placed-copy container
     sub+0x188 via 0x1408cb1c0 @0x1403921f1; (iii) copy heap placed
     records from ptr container sub+0x48 into inline 0x40 records at
     sub+0x188 (grow 0x1408e3b40, ctor 0x1402e4360 head, then copy
     +0x30/+0x34/+0x20q/+0x28 + both strings) gated by the predicate
     in (3); (iv) free cell container sub+0x1d0 @0x140392314-323;
     (v) append W*H cell records via 0x1408caf70 (0x3c stride,
     helper zeroes record + qword 1 @+0x14/+0x24/+0x34), storing
     pos=(x,0,y) and setting flag bit0 @+0xc @0x140392340-357;
     (vi) apply stored flip byte via 392540 per bit.
     The sub+0x188/sub+0x1d0 containers were unnamed padding in
     TYPES-E s17; now laid out (see TYPES-E s18).

  3. **392480 semantics CORRECTED (SYMBOLS-E s17 name superseded):
     `..._placed_record_should_copy` returns 1=copy, 0=skip.**
     Validates query triple within dims and [rec+0x24]==0 (invalid
     -> 0 @0x140392530); probes sub+0x48 ptr container: a pointer-
     equal elem is skipped (continue @0x140392518, so a record does
     not match itself when 3921c0 copies the container it reads);
     a different elem with equal triple AND (equal +0x34 OR the
     {0,1} pair in either order @0x140392504-516) -> duplicate -> 0;
     loop exhaustion -> 1 @0x140392523. All 4 E8 callers use it as
     this gate: 3921c0 @0x140392229, slot120 0x140394840 @0x140394d38,
     0x140609250 @0x140609388, 0x1407c8c00 @0x1407c932f.

  4. **Placed-record WRITERS FOUND + relink decoded (s17 step 1 done).**
     Writer chain: micro slot76 0x140395660 calls generic exchange
     0x14090cee0 with node name "microprocessor_definition"
     (0x140b72f88 @0x14039568d) and &subobject on stack @0x14039569d;
     90cee0 dispatches to `..._exchange_fields 0x1403900d0`, which at
     its tail calls `..._placed_records_exchange_list 0x14090c940`
     (rcx=ctx, &sub+0x48 stack arg @0x140390440-452).
     90c940 (1438B): mode0 named-data finds list "nodes"
     (0x140b5b980) of children "n" (0x140ae2018), allocs 0x58 records
     (0x14095ca68 @0x14090ca70 + ctor 0x1402e4360 @0x14090ca88), zeroes
     +0x40/+0x48/+0x50, appends POINTER to sub+0x48 (grow 0x1408e2260),
     per-record exchange 0x140372eb0 @0x14090cae4 (which first calls
     generic node exchange 0x140909310 "node", then exchanges int
     +0x40 "id", +0x50 "component_id", +0x54 "built_slot_index");
     mode1 stream clears the container first (0x1408c6410
     @0x14090cd0f), reads u16 count and REJECTS count outside
     1..0x8000 ((count-1)>0x7fff -> abort @0x14090cd5e-69) - a bound
     the dims exchange lacks (see 6).
     Record (0x58, ctor defaults string1="logic node", string2=""):
     +0x20/+0x24/+0x28 pos triple, +0x30 type, +0x34 flag, +0x38 int,
     +0x40 id, +0x48 linked-child ptr, +0x50 component_id, +0x54
     built_slot_index (full layout in TYPES-E s18).
     `0x140391620` is NOT a clearer (corrects s17 wording): it RELINKS
     each record - if component_id!=0, finds elem with [elem+8]==id
     in child registry sub+0x128 and stores it at rec+0x48
     @0x140391677-6bc; if ==0 calls ensure-child 0x1403916f0, which
     after registry scans calls factory 0x1403919b0(sub,
     [rec+0x30], [rec+0x34]) (switch on flag 0/1/5/6/7, e.g. alloc
     0x108 @0x1403919e9), registers the child in sub+0x128 with a
     fresh id (++[sub+0x70] id_counter -> [child+8]), copies floats
     +0xc/+0x10 from a matched registry elem, and writes back
     rec+0x50=new id, rec+0x48=child @0x140391934-996. Then tail-jmps
     0x14038f120(sub+0x78). Slot120 consumer 0x140394840 (vt slot120
     qword-verified) dispatches through rec+0x48: type==1 -> linked
     child's container at +0x38, vcall *0x70; else container at +0x20,
     vcall *0x50 @0x140394d45-de7. Other 391620 callers in editor/
     placement code (0x1407bc9bf, 0x1407c71d0..., 0x1408024b2 per
     e18_bounds_out.txt) presumably create records the same way;
     not decoded this session.

  5. **Grid subobject exchange decoded: `0x1403900d0` (965B).**
     Strings +0x20 "name" / +0x30 "description" (0x1408f7410);
     ints +0x40 "width" (0x140b883b0), +0x44 "length" (0x140b5dcf8),
     +0x70 "id_counter", +0x74 "id_counter_node" (0x1408f36c0 mode0 /
     stream dword mode1 @0x1403901e6/@0x140390248); byte +0x1e8
     "transform_index" (0x1408f3200 @0x140390357); 16-int array at
     +0x60 named "sym%u" (loop @0x1403903b0-43a); placed list via
     90c940; sub-subobject +0x78 under "group" via 0x14090c700
     @0x140390470 (runs in both modes, at the 0x140390457 exit).

  6. **Dims clamp REFUTED as existing - proposed fix (a) STRENGTHENED.**
     Verified end-to-end, no clamp anywhere on the path:
     exchange 3900d0 reads/writes width/length raw in both modes
     (mode1: only check is >=4 stream bytes remaining
     @0x1403901d4/@0x140390236); slot76 calls refresh 394eb0
     immediately after exchange with no intervening clamp
     (@0x14039569d -> @0x1403956b1, gate only on mode bits);
     refresh -> relink 391620 -> rebuild 3921c0 -> 392640, whose
     loops are unsigned (`test %ecx,%ecx; je` / `jb` vs raw
     [sub+0x40]/[sub+0x44] @0x140392678-695) allocating
     2WH+2W+2H surface130 elems. A crafted save/stream with
     width=length=0x7fffffff (or negative, i.e. huge unsigned)
     therefore drives an effectively unbounded allocation loop in
     392640 on load, and 397d70/slot81-83/392480 all consume the same
     raw dims inconsistently (only slot65 0x1403960d0 unsigned-
     clamps 1..32, for its own count formula only). Note the placed-
     record stream path DOES bound its u16 count (item 4), so the
     dims path is the outlier.
     Proposed fix (read-only, not applied): store an unsigned
     clamp(1..32) (mirroring slot65 immediates 1/0x20
     @0x1403960e0-e9) back into sub+0x40/sub+0x44 at the top of
     392640 (single choke point covering exchange, editor and
     Lua paths alike), or equivalently right after the mode1 reads
     in 3900d0 (@0x1403901f4/@0x140390256). Storing back (rather
     than clamping locals only) keeps slot81/82 bounds, slot83
     area, 392480 bounds test and 397d70 in agreement with the
     surfaces actually built. Risk: if any legitimate serialized
     grid exceeds 32 in a dimension, slot65's formula already
     miscounts it today, so 32 is the de-facto design max; a human
     should still confirm against editor save data before applying.

- Proposed fixes: item 6 above (dims clamp in 392640 entry or 3900d0
  after mode1 reads; do not apply without confirming legit max grid
  size in editor data). No other changes proposed. Perf note (no
  change without counts): every slot76 exchange-mode refresh now
  provably runs the full pipeline - relink+ensure-child scan of all
  placed records, destroy+realloc of all A/B surfaces, placed-record
  copy, WH cell rebuild, and per-bit flip application each re-walking
  A+B. At design-max 32x32 that is 2176 surface allocations plus
  registry scans per refresh; worth profiling if microprocessor-heavy
  vehicle loads hitch.

- Exact next steps for the following session:
  1. Decode factory 0x1403919b0 child types (flag +0x34 values
     0/1/5/6/7 -> alloc sizes/ctors) and the sub+0x78 "group"
     subobject exchange 0x14090c700 / clear 0x14038f120 - completes
     the placed-record lifecycle (who the linked children are).
  2. 0x1403916f0 middle section (containers sub+0x110/sub+0x128
     scans @0x1403917a0-18ef, stale-child removal via 0x1408c65d0 /
     0x140390ca0) - only head/tail decoded this session.
  3. 0x140397d70 category classification (still open from s17
     step 1 remainder) - which of the 6 lists is corners/edges/
     interior/centre, matching slot65's formula grouping at
     0x1403960d0.
  4. Container B purpose (slot78 callers) - still open; check B-lane
     for slot78 (+0x270) call sites.
  5. Still open from s16/s17: host+0x140 Lua damage queue drain;
     slot89/90 remaining override bodies (hand heavy ones to B);
     49bb80 containers (B lane); 4a50f0 remaining call sites; bin
     format (G) and definition+0x58 (B). Sea-floor fix (s13)
     coordination with G unchanged.
  6. Restore PROGRESS-E sessions 1-12 + registration session-13 if
     transcripts surface; keep appending (do not overwrite).

## 2026-12-09 01:30 UTC (session 18)
- What I looked at this session: FOCUS.md, ../GOAL.md, PROGRESS-E session 17 (next steps 1-3), SYMBOLS-E/TYPES-E. No Ghidra/REA per FOCUS; objdump + python pefile scan only. Investigated session-17 follow-ups: (a) direct callers of microprocessor grid search slots 77/78/79 (0x1403959b0/0x140395d00/0x140395b50) via E8 scan; (b) inspected 0x140397d70 (microprocessor_grid_build_placement_matrices, 3583B) layout/alloc pattern (6 lists). Binary SHA-256 unchanged (d854d6...).
- Concrete findings:
  1. **No direct E8 callers found for micro grid search slots 77/78/79 (0x1403959b0, 0x140395d00, 0x140395b50).** Scanned .text E8 call targets for those three: none. They are expected to be vtable-dispatched (microprocessor vtable 0x140b90a28 per session 17). Container B (`find_grid_surface_b`, slot78, searches comp+0x300 size/cap/offset at +0x308/+0x30c/+0x310 over A/B-like sibling container) has no observed direct call sites in text; its role remains "second search container" with only internal microprocessor use implied by writer/slot layout (needs B-lane confirmation if a physics/other consumer exists).
  2. **0x140397d70 (6 placement-matrix lists) structure confirmed (partial).** Builds 6 {ptr,count} pairs into out struct (rcx) via `0x1408c6290` allocations: list entries at out+0x10, +0x20, +0x30, +0x40, +0x50 observed (and base+0x00 implied by 0x10-stride pattern across 6 slots). Each record is a 0x80-byte block (16 doubles) converted per record by `0x140179da0` in callers (session 17). Cleanup via `0x140398b70` frees the 6 arrays. Full per-category classification (which slot = corners/edges/interior/center matching slot65 formula grouping) not decoded end-to-end this session (large function); session-17 note stands.
  3. **Dims clamp (proposed fix a, session 17) still unverified.** Did not trace the full slot76 exchange chain into field writes for [sub+0x40]/[sub+0x44] beyond noting 0x1403956b1 calls 0x140394eb0 then exchange helpers (0x14090cee0 appears as caller in e18_bounds_out). No evidence of a clamp on raw stored dims in the writer path checked earlier (0x140392640 loops raw W/H); risk remains theoretical pending exchange-side review.
- Proposed fixes: none applied (read-only). Session-17 proposed fix (a) remains a defensive suggestion pending confirmation that save/exchange paths do not clamp dims to 1..32.
- Exact next steps for the following session:
  1. Continue decoding 0x140397d70 category mapping (trace which output slot indices correspond to the 6 template groups used by slot66/slot87 and slot65's vert-count formula). Consider dumping key loops around the classification branches.
  2. Verify/refute dims clamp: inspect 0x14090cee0 / 0x1409059d0 exchange helpers for writes to microprocessor grid subobject dims (+0x40/+0x44 relative to comp+0x148 base) and any bounds checks.
  3. Still open: host+0x140 Lua damage queue drain (since session 10); slot89/90 remaining override bodies (B); 49bb80 containers (B); 4a50f0 call sites; bin format (G), definition+0x58 (B); restore PROGRESS-E sessions 1-12 history if available.

## 2026-12-09 02:04 UTC (session 19)

- What I looked at this session: FOCUS.md, ../GOAL.md, PROGRESS-E sessions 13-18. Took
  session-18 next step 2 (verify/refute dims clamp) to completion, plus supporting
  E8-call-site census. No Ghidra/REA per FOCUS; objdump + python/pefile (.text E8 scan,
  .pdata not needed). New scratch in worker-E/: `e19_90cee0.txt`, `e19_9059d0.txt`,
  `e19_394eb0.txt`, `e19_7f8de0.txt`, `e19_scan.py`, `e19_scan2.py`, `e19_scan3.py`.
  Binary SHA-256 re-verified `d854d69835917fc5...` (full GOAL hash matches). SYMBOLS-E/
  TYPES-E not appended (no new function names or layouts; existing microprocessor grid
  entries from sessions 17-18 stand).

- Concrete findings:

  1. **Dims clamp REFUTED end-to-end (proposed fix (a) session 17/18 STRENGTHENED).**
     No clamp exists anywhere on the microprocessor grid dimension path:
     - Exchange `microprocessor_grid_exchange_fields 0x1403900d0`: width (+0x40) and
       length (+0x44) are read/written raw in both modes. Mode0 uses the generic
       field helpers (0x1408f36c0-style) with no bounds; mode1 only checks
       `stream remaining bytes >= 4` (@0x1403901d4/@0x140390236 `cmpl $4,0x10(%rdx)`;
       `jb` abort @0x1403901fd/@0x14039025f). No comparison against 1..32.
       (Evidence: `e18_3900d0.txt` lines ~79-116.)
     - Refresh `microprocessor_grid_rebuild_surfaces_cells_and_placed 0x140394eb0`
       calls relink 0x140391620, surface rebuild 0x1403921c0, flip apply 0x1403923e0
       but never touches +0x40/+0x44. (Evidence: `e19_394eb0.txt`.)
     - Surface builder `microprocessor_grid_build_surface_containers 0x140392640`
       loops on raw stored dims: outer `mov 0x40(%r15),%ecx; test %ecx,%ecx; je exit`
       (@0x14039267e-88) and inner `cmpl $0,0x44(%r15); jbe` (@0x140392690-95),
       allocating 0x130-byte surface130 elems (2WH+2W+2H) with no upper bound.
       (Evidence: `e17_392640.txt` / this session's objdump.)
     - Editor path spot-check `0x1407f8de0` writes dims via `movups %xmm1,0x40(%rax)`
       with no clamp before calling refresh @0x1407f8e2a. (Evidence: `e19_7f8de0.txt`.)
     - Only `slot65 0x1403960d0` clamps (unsigned 1..32, immediates 1/0x20
       @0x1403960e0/e9), and only for its own vert-count formula, so the
       surfaces actually built and the count formula already disagree for any
       dim >32 today.

  2. **Refresh is a shared choke point across 7 callers.** E8 scan of 0x140394eb0
     returns 7 direct call sites: slot76 exchange path 0x1403956b1 plus editor/
     placement paths 0x1407f8e2a, 0x1407f9403, 0x1407fb70e, 0x14080ad88,
     0x14080c718, 0x14080d6c0. A single clamp at the top of 0x140392640 (or
     right after the mode1 reads in 0x1403900d0) therefore covers exchange,
     editor and Lua paths alike. `0x140392640` itself has a single direct caller
     0x1403921e2 (inside the rebuild pipeline), so clamping there is sufficient
     and minimal. (Evidence: `e19_scan3.py` output recorded above.)

  3. **Risk restated precisely.** A crafted save/stream (or any path that
     stores width/length) with width or length = 0x7fffffff (or any value whose
     unsigned interpretation is huge) drives 0x140392640's outer/inner loops to
     allocate an effectively unbounded number of 0x130-byte surface130 objects on
     load/refresh, in addition to the WH cell rebuild in 0x1403921c0 and the
     placed-record loops. The placed-record stream path DOES bound its u16 count
     (1..0x8000 @0x14090cd5e-69), so the dims path is the outlier. No crash
     protection observed (no try/catch in these helpers). Treat as a
     denial-of-service / memory-exhaustion vector on load of untrusted saves;
     severity depends on whether save loading validates dims upstream of the
     exchange (not checked this session).

- Proposed fixes (read-only; not applied):
  (a) **Microprocessor grid dims clamp** (strengthens session-17 (a) and
      session-18 item 6): store an unsigned clamp to [1,32] back into
      sub+0x40 (width) and sub+0x44 (length) (relative to comp+0x148) at the
      top of `microprocessor_grid_build_surface_containers 0x140392640`
      (single choke point covering all 7 refresh callers), mirroring slot65's
      immediates 1/0x20 @0x1403960e0/e9. Storing back (not clamping locals
      only) keeps slot81/82 bounds, slot83 area, 0x140392480 bounds test and
      0x140397d70 in agreement with the surfaces actually built. Alternative
      equivalent site: immediately after the mode1 reads in 0x1403900d0
      (@0x1403901f4/@0x140390256). Risk: if any legitimate serialized grid
      exceeds 32 in a dimension, slot65's formula already miscounts it today,
      so 32 is the de-facto design max; confirm against editor save data before
      applying. Do not apply without that confirmation.

- Exact next steps for the following session:
  1. Confirm/refute upstream validation: trace the save-load entry that reaches
     slot76 exchange for microprocessors (0x14090cee0 mode1 path) for any dims
     check before 0x1403900d0; if one exists, downgrade (a) to defensive only.
     Also check whether editor (0x1407f8de0 path) can produce dims >32 through
     normal UI (would make the clamp observable as a behaviour change).
  2. Still open from prior sessions: 0x140397d70 category mapping (which of the
     6 placement-matrix lists = corners/edges/interior/centre); host+0x140 Lua
     damage queue drain (world-tick callees of 0x14086a4c0 beyond
     851de0/855e20/85f6a0/5891f0; per-vehicle elem+0x148 queue in
     0x14072ec10); slot90/92 override bodies (E-lane call sites of *0x2e0);
     49bb80 containers (B lane); 4a50f0 remaining call sites; bin format (G)
     and definition+0x58 (B); sea-floor fix (session 13) coordination with G.
  3. Restore PROGRESS-E sessions 1-12 + registration session-13 if transcripts
     surface; keep appending (do not overwrite).

## 2026-12-09 02:30 UTC (session 20)

- What I looked at this session: FOCUS.md, ../GOAL.md, PROGRESS-E sessions 13-19.
  Took session-19 next step 1 (confirm/refute upstream validation for the
  microprocessor grid dims proposed fix (a)). No Ghidra/REA per FOCUS;
  objdump + python/pefile (E8 call-site census, .pdata bounds, byte scan
  for vtable slot31 dispatch not needed) only. Binary SHA-256 re-verified
  `d854d69835917fc538e1a47216679729d26550ac96f94fead69109d8480c86e0`.
  New scratch: `e20_scan.py`, `e20_vt.py`, `e20_vt2.py`, `e20_callslot.py`,
  `e20_scan2.py`, `e20_scan3.py`, `e20_scan4.py`, `e20_slot31.py`, `e20_func.py`.
  SYMBOLS-E/TYPES-E not appended (no new function names or layouts).

- Concrete findings:

  1. **No upstream validation/clamp on the dims path (proposed fix (a)
     session 17/18/19 STRENGTHENED, not downgraded).**
     - `microprocessor_grid_subobject_exchange_fields 0x1403900d0` is the
       sole deserialization boundary for width (+0x40) / length (+0x44). It
       has exactly two callers, both inside the generic node exchange
       `0x14090cee0`: `0x14090cfa8` (first node) and `0x14090d070` (second),
       with no intervening bounds check in either call path (verified by
       disassembly of `0x14090cee0` @0x14090cf90-0x14090d075). Mode0 uses
       the generic int field helpers with no bounds; mode1 only checks
       `stream remaining bytes >= 4` (@0x1403900d0 @0x1403901d4/@0x140390236).
     - The generic exchange `0x14090cee0` itself does no dims validation
       before calling `0x1403900d0` (node lookup by name only).
     - Editor/refresh path `0x1407f8de0` (inline within `0x1407f6c10`)
       writes dims via `movups xmm1, [rax+0x40]` with no clamp before calling
       `microprocessor_grid_relink_placed_records 0x140391530` and
       `microprocessor_refresh_grid_state 0x140394eb0` (verified
       @0x1407f8de0-0x1407f8e2a). Whether the UI control feeding xmm1 bounds
       the value was not verified (the enclosing function is 16 KB and the
       UI call chain upstream was not decoded this session).
     - The only clamp anywhere on this path remains `slot65 0x1403960d0`,
       which unsigned-clamps to 1..32 (immediates 1/0x20 @0x1403960e0/e9)
       but only for its own vertex-count formula, so surfaces built and the
       count formula already disagree for any dim > 32.
     - `microprocessor_grid_build_surface_containers 0x140392640` still loops
       on the raw stored dims (outer `mov [sub+0x40],ecx; test; je`
       @0x14039267e-88; inner `cmpl $0,[sub+0x44]; jbe` @0x140392690-95),
       allocating 0x130-byte surface130 elems (2WH+2W+2H) with no upper
       bound. `0x140392640` has a single direct caller `0x1403921e2` (inside
       the rebuild pipeline `0x1403921c0`), so clamping there covers all 7
       refresh callers (`0x1403956b1` + six editor paths).
  2. **Risk restated (unchanged, now with end-to-end confirmation).**
     A crafted save/stream (or any path that stores width/length) with a
     huge unsigned dimension drives an effectively unbounded allocation loop
     in `0x140392640` on load/refresh, plus the W*H cell rebuild in
     `0x1403921c0` and placed-record loops. The placed-record stream path
     DOES bound its u16 count (1..0x8000 @0x14090cd5e-69), so the dims path
     is the outlier. No try/catch observed in these helpers. Treat as a
     denial-of-service / memory-exhaustion vector on load of untrusted saves.
     Severity unchanged: depends on whether any outer loader validates dims
     before the exchange; none was found in the exchange boundary itself, and
     none is expected at this layer.

- Proposed fixes (read-only; not applied):
  (a) **Microprocessor grid dims clamp** (final form): store an unsigned
      clamp to [1,32] back into sub+0x40 (width) and sub+0x44 (length)
      (relative to comp+0x148) at the top of
      `microprocessor_grid_build_surface_containers 0x140392640` (single
      choke point covering all 7 refresh callers), mirroring slot65's
      immediates 1/0x20 @0x1403960e0/e9. Storing back (not clamping locals
      only) keeps slot81/82 bounds, slot83 area, 0x140392480 bounds test and
      0x140397d70 in agreement with the surfaces actually built. Alternative
      equivalent site: immediately after the mode1 reads in 0x1403900d0
      (@0x1403901f4/@0x140390256). Risk: if any legitimate serialized grid
      exceeds 32 in a dimension, slot65's formula already miscounts it today,
      so 32 is the de-facto design max; confirm against editor save data
      before applying. Do not apply without that confirmation.
  (b) No other changes proposed this session.

- Exact next steps for the following session:
  1. Confirm/refute whether the editor UI can produce dims > 32: decode the
     control feeding xmm1 in the enclosing function 0x1407f6c10 (or its
     callers) and check for a 1..32 bound; if bounded, downgrade (a) to a
     save-load-only hardening. If unbounded, (a) is also a correctness fix.
  2. 0x140397d70 category mapping (still open): which of the 6 placement-
     matrix lists correspond to corners/edges/interior/centre, matching
     slot65's formula grouping at 0x1403960d0. Needs the clamped-dim loops
     decoded; start from the function head already captured
     (e17_397d70.txt / e18 bounds).
  3. Host+0x140 Lua damage queue drain (still open since session 10):
     world-tick callees of 0x14086a4c0 beyond 851de0/855e20/85f6a0/5891f0;
     per-vehicle elem+0x148 queue in 0x14072ec10. Large; consider splitting
     across sessions or handing the queue-drain half to a Ghidra worker.
  4. Slot90/92 override bodies (E-lane call sites of *0x2e0); 49bb80
     containers (B lane); 4a50f0 remaining call sites; bin format (G) and
     definition+0x58 (B); sea-floor fix (session 13) coordination with G.
  5. Restore PROGRESS-E sessions 1-12 + registration session-13 if
     transcripts surface; keep appending (do not overwrite).

## 2026-12-09 02:35 UTC (session 21)

- What I looked at this session: FOCUS.md, ../GOAL.md, PROGRESS-E sessions 13-20, SYMBOLS-E/TYPES-E tails. Took session-18 next step 1 (factory child types) and session-20 next step 1 (editor/UI dims bound check) partially. No Ghidra/REA per FOCUS; objdump + python/pefile only. New scratch: none new beyond reusing e19_7f8de0.txt. Binary SHA-256 re-verified d854d69835917fc538e1a47216679729d26550ac96f94fead69109d8480c86e0. SYMBOLS-E appended (microprocessor_grid_child_factory).

- Concrete findings:

  1. **Microprocessor child factory decoded (`microprocessor_grid_child_factory 0x1403919b0`, 347B).**
     Signature `(grid_subobject rcx, variant rdx, child_flag r8d)`. Dispatch on child_flag
     (decrement chain @0x1403919b9-dc): 0 -> alloc 0xb8, ctor 0x14038cdb0 (variant 0) or
     0x14038cf10 (variant 1); 1 -> alloc 0xb8, ctor 0x14038d070/0x14038d1d0; 5 -> alloc
     0x1b8, ctor 0x14038d330/0x14038d570; 6 -> alloc 0x4e8, ctor 0x14038d770/0x14038d990;
     7 -> alloc 0x108, ctor 0x14038daf0/0x14038dd80; flags 2/3/4 -> null (return 0).
     rdx (variant 0/1) selects the ctor variant within each alloc size. Called only from
     0x1403916f0 (ensure-child) @0x1403919a0, after the sub+0x128 registry scan. This
     completes session-18 next step 1 (who the linked children are): flags 0/1 produce
     small (0xb8) children, flag 5 a 0x1b8 child, flag 6 a large 0x4e8 child, flag 7 a
     0x108 child; flags 2-4 produce no child (record skipped in dispatch). Note: no
     null-check on the 0x14095ca68 allocation before the ctor call (OOM would deref null);
     likely non-issue because the allocator does not return null in practice, but flagged.
     (Evidence: objdump 0x1403919b0-0x140391b0a, this session.)

  2. **Editor/UI dims bound check: no clamp found on the consumer side (negative result).**
     The microprocessor component state fields rsi+0x14a0/+0x14b0/+0x14c0 are read-only in
     the binary's direct stores (no movups/movaps/movsd/movss store to [reg+0x14a0] anywhere
     in .text; only reads in the 0x1407d6/0x1407e9/0x1407ed/0x1407f0/0x1407f1/0x1407f8/
     0x1407fb/0x14080f/0x140810 consumer range). Checked the small consumer
     0x1407edf0d (fn 0x1407edf0d-0x1407edfa2): it only forwards dims to 0x1407edfd0 with
     no comparison against 1..32. The dims therefore flow from component state populated via
     the exchange path 0x1403900d0 (no clamp, established sessions 19-20) or editor paths;
     no evidence of a 1..32 bound anywhere on the path checked. The proposed clamp (a)
     (sessions 17-20) remains a hardening/correctness fix, not downgraded. Full upstream
     editor control decode (0x1407f6c10, 16KB) was not completed this session; the field
     is not written directly in that function either.
     (Evidence: grep of objdump for stores to [reg+0x14a0] empty; e19_7f8de0.txt.)

  3. **No other new names this session beyond the factory above.** Existing microprocessor
     grid entries (sessions 17-20) stand; no corrections.

- Proposed fixes: unchanged from sessions 17-20:
  (a) Microprocessor grid dims clamp at top of 0x140392640 (or after mode1 reads in
      0x1403900d0), unsigned [1,32], store back. Still unapplied, read-only proposal.
  (b) Sea-floor desync missing copy in 0x14057abf0 (session 13) still pending coordination
      with G (netcode lane).

- Exact next steps for the following session:
  1. Decode 0x140397d70 category mapping (which of the 6 placement-matrix lists =
     corners/edges/interior/centre), matching slot65 formula grouping at 0x1403960d0.
     Start from e17_397d70.txt / e18 bounds (already captured).
  2. Host+0x140 Lua damage queue drain (still open since session 10): world-tick callees
     of 0x14086a4c0 beyond 851de0/855e20/85f6a0/5891f0; per-vehicle elem+0x148 queue in
     0x14072ec10. Large; split across sessions or hand queue-drain half to a Ghidra worker.
  3. Slot90/92 override bodies (E-lane call sites of *0x2e0): only two text call sites
     found (0x1404ac1f2 in render path 0x1404ab490, 0x1405b48cd in 0x1405b45d0); these
     are render/mesh overrides, may be better handed to B (render lane).
  4. 49bb80 containers (B lane); 4a50f0 remaining call sites; bin format (G) and
     definition+0x58 (B); sea-floor fix coordination with G.
  5. Restore PROGRESS-E sessions 1-12 + registration session-13 if transcripts surface;
     keep appending (do not overwrite).

## 2026-12-09 03:00 UTC (session 22)

- What I looked at this session: FOCUS.md, ../GOAL.md, PROGRESS-E sessions 13-21 (tail), SYMBOLS-E/TYPES-E tails, CONFLICTS.md. Continued the open "host+0x140 Lua damage queue drain" item (sessions 10/14/16/17/18/19/20/21) by fully decoding the previously-unnamed per-component enqueue helper `0x14072ec10` (dump already in worker-E/e11_72ec10.txt; no new r2/objdump). Binary SHA-256 re-verified `d854d69835917fc538e1a47216679729d26550ac96f94fead69109d8480c86e0`. SYMBOLS-E/TYPES-E appended (one function + two structs).

- Concrete findings:
  1. **Named `0x14072ec10` -> `enqueue_damage_event_into_component_queue_148`** (was unnamed in SYMBOLS-E; vtable-dispatched, single qword reference at `0x140b1d220`, no direct E8 callers). Signature `(void* component, int32_t id, uint8_t flag)` (rcx=component, edx=id, r8b=flag). Behaviour: searches the component+0x10 hash ring for an entry whose +0x04 == id; on a hit it inserts a fresh 0x30-byte record into the open-addressing queue at component+0x148 (base ptr @+0, cap @+8, offset @+0x0c, count @+0x10; stride 0x30, addressed as base[slot*6]) with id@+0x00, slot_state@+0x04 = -1, double@+0x08 = 0.0, flag@+0x14 = passed flag, and ptrs@+0x18/+0x20/+0x28 copied from component+0x70/+0x78/+0x80; then calls `0x14030fcb0(component+0xbaef0, &local, -1)` and, if it returns non-null, overwrites the record's +0x18/+0x20/+0x28 from the result. If the probed slot already has slot_state == -1 (free), the tail path at 0x14072edf6 only updates flag@+0x14 on that record and returns (no new allocation, no transform call). Full queue-record layout recorded in TYPES-E (e_component_queue_148_record / e_component_queue_148_container).
  2. **Drain side located (incremental, not fully decoded).** The tail of the big world-tick function `0x14086a4c0` (lines 795-879 of e8_86a4c0.txt) drains a separate hash-ring container at arg3 (r15) +0xcd078 (size @+0xcd088, cap @+0xcd080, base @+0xcd078): it walks slots, decrements the refcount at record+0x08, frees the 0xd0 record + 0x10 node when it hits zero, nulls the slot, then compacts the ring (shifts later entries back). This is the consumption side of the same queue family; the exact producer->consumer handoff (which field links the 0x30 enqueue record to the 0xd0 drain record) is not yet established. Callees feeding it (0x14085e920, 0x140851de0, 0x140855e20, 0x14085f6a0, 0x14085891f0, 0x1408589730) are invoked earlier in the same function; their per-role decode is still open.
  3. Negative/limitation: no direct callers of 0x14072ec10 in .text (vtable-dispatched), so the exact call site that enqueues a given damage event was not identified this session; the enqueue's owning component class (vtable at 0x140b1d218, no RTTI observed) is likewise unidentified.

- Proposed fixes: none applied (read-only). No new patch proposed this session; the dims-clamp (sessions 17-20) and sea-floor (session 13) proposals stand unchanged.

- Exact next steps for the following session:
  1. Decode the drain-side link: identify which field of the 0x30 enqueue record (0x14072ec10) is consumed by the 0x14086a4c0 tail drain / the callees 0x14085e920/0x140851de0/0x140855e20/0x14085f6a0/0x14085891f0/0x1408589730, to establish the full Lua damage queue lifecycle (enqueue -> tick -> drain) and any missing bounds/overflow handling.
  2. Identify the vtable owner of 0x140b1d218 (the class that enqueues) via its other slots / nearby strings, to give 0x14072ec10 a c_class::method name (last line wins).
  3. Still open from prior sessions: 0x140397d70 category mapping (6 placement-matrix lists); slot89/90/92 override bodies (render lane handoff); 49bb80 containers (B lane); 4a50f0 remaining call sites; bin format (G) and definition+0x58 (B); sea-floor fix coordination with G; restore PROGRESS-E sessions 1-12 if transcripts surface. Keep appending (do not overwrite).

## 2026-12-09 14:39 UTC (session 23)

- What I looked at this session: FOCUS.md, ../GOAL.md, PROGRESS-E sessions
  13-22, SYMBOLS-E/TYPES-E tails, CONFLICTS.md (E-lane: 0x140391620/16f0/19b0
  vs G, 0x1402e4360 vs J - names left as-is, no re-verification claimed).
  Took session-22 next steps 3/1 partially: fully decoded
  `microprocessor_grid_build_placement_matrices 0x140397d70` (3583B,
  open since s17) and its two consumers slot66 `0x140396160` / slot87
  `0x140396590`, plus `slot65 0x1403960d0` cross-check. No Ghidra/REA per
  FOCUS; objdump + python/pefile (global float decode, frame arithmetic,
  jump-table parse) only. New scratch in worker-E/: `e23_slot65.txt`,
  `e23_alloc6290.txt` (397d70 body reused from e17_397d70.txt, slot66/87
  from e17_396160/e17_396590.txt). Binary SHA-256 re-verified
  `d854d69835917fc538e1a47216679729d26550ac96f94fead69109d8480c86e0`.
  SYMBOLS-E/TYPES-E session-23 blocks appended (incl. in-session
  corrections; last line wins).

- Concrete findings:

  1. **397d70 allocation pattern (W1/H1 = unsigned clamp 1..32 of
     [sub+0x40]/[sub+0x44], @0x140397de3-e27 - same clamp as slot65).**
     Six lists at out+0x00/+0x10/+0x20/+0x30/+0x40/+0x50 {ptr,+8 count}
     allocated via `array_alloc_80byte_records 0x1408c6290` (new symbol;
     0x80-elem array, zero-init + qword 1.0 on diagonal +0/+0x28/+0x50/+0x78
     @0x1408c62e3-f8):
     - out+0x00 cnt = 2*(W1+H1)-4 (@0x140397e39 edx=ebx)
     - out+0x10 cnt = 2*(W1+H1)-4 (@0x140397e47)
     - out+0x20 cnt = (W1-1)*(H1-1) (@0x140397e70, imul @0x140397e64)
     - out+0x30 cnt = 4 (@0x140397e7d)
     - out+0x40 cnt = 2*(W1+H1)-4 (r12 @0x140397e82, edx=ebx @0x140397e86)
     - out+0x50 cnt = W1*H1 (@0x140397ea3, edx=esi*W1 @0x140397e96)
     Fill: corner records 0..3 (offsets +0/+0x80/+0x100/+0x180) written
     into BOTH out+0x00 and out+0x30 lists with rotation
     sin/cos(-pi/2) (0x1409d8600/0x1409da6b0 on double from global
     0x140bb5280 = -1.5707963705062866; sin=-1 negates both row copies
     @0x140397efe): rec0 identity @0x140397f4c, rec1 x=(W1-1)*0.25f
     @0x140398077, rec2 x=(W1-1)*0.25+z=(H1-1)*0.25 @0x14039819d,
     rec3 z=(H1-1)*0.25 @0x1403982bb. Interior+edge pair loops
     @0x1403983b0-5ac / @0x140398610-81f write 2 records/cell into
     out+0x10 and out+0x40. Density loop @0x140398890-933 writes
     (W1-1)x(H1-1) records into out+0x20 (matches its alloc). Final
     loop @0x140398990-b07 writes W1xH1 records into out+0x50 (matches
     its alloc) via `0x14017a9a0` int-matrix build.

  2. **List -> template pairings SETTLED (both consumers identical).**
     Frame arithmetic: slot66 listbase = rsp+0x40 = rbp-0xc0 (rbp =
     entry_rsp-0x148, rsp = rbp-0x100 after sub 0x210); slot87 listbase
     = rsp+0x50 = rbp-0xb0 (rbp = entry_rsp-0x1a8, rsp = rbp-0x120).
     - out+0x00 -> def+0x1430 (slot66 @0x140396373, slot87 @0x140396787)
     - out+0x10 -> def+0x14d0 (@0x1403963e3 / @0x1403967e7)
     - out+0x40 -> def+0x1570 (@0x140396452 / @0x140396847)
     - out+0x30 -> def+0x1610 (@0x1403964b4 / @0x1403968a7)
     - out+0x20 -> def+0x16b0 (@0x140396514 / @0x140396907)
     - out+0x50 (W1*H1 centres) -> slot66: unused; slot87: sixth loop
       @0x140396952-a26 copies each matrix into a fresh 0x120 node
       (0x1408cffc0; matrix @+8..+0x87, ints @+0x110/114/118, byte
       +0x11d=1, byte +0x11e=[def+0x7f0], word +0x11f=0x0101).
     This closes the s17/s18 "which list is corners/edges/interior"
     question at the allocation+pairing level. Rotation detail (which
     of the 4 diagonal entries the pi/2 pair lands on) is recorded as
     not fully decoded - sin=-1 applied to both matrix rows in the
     source pattern; a human/B lane can settle it from e17_397d70.txt
     lines 82-151 if needed.

  3. **Slot65 coefficient "bug" REFUTED (in-session correction).**
     `get_vertex_count 0x1403960d0` coefficients are template+0x10
     vert-count fields, not template bases: [def+0x1440]=[tmpl1430+0x10]
     and [def+0x1620]=[tmpl1610+0x10] (x4: lists 0+3 corner records);
     [def+0x14e0]=[tmpl14d0+0x10] and [def+0x1580]=[tmpl1570+0x10]
     (x (2*(W1+H1)-4): lists 1+4); [def+0x16c0]=[tmpl16b0+0x10]
     (x (W1-1)*(H1-1): list2). Slot65 agrees with both consumers.
     No patch proposed for this.

  4. **Remaining anomaly (reported, not a proposed patch):**
     out+0x00 is allocated 2*(W1+H1)-4 records but only 4 corner
     records are filled into it before the interior loops (which
     target out+0x10/out+0x40). For W1=H1=32 that is 124 allocated vs
     4 filled; slot66/87 then iterate the full out+0x00 count
     (124) reading zero/diagonal-only records beyond index 3 -
     either intended (extra identity matrices) or an alloc-count
     reuse of ebx. Separately the interior loop head compares
     [rsp+0x20]=(W1-1) against esi @0x140398366 and loads the inner
     bound r13d from the SAME [rsp+0x20] slot @0x140398385
     (`44 8b 6c 24 20`) rather than an (H1-1) slot - if that load is
     not a decode error, the loop is (W1-1)x(W1-1) and overruns the
     (W1-1)*(H1-1) out+0x20 alloc when W1>H1. Needs a careful re-dump
     of 0x140398360-0x1403985cc before treating either as a bug;
     recorded here so the next session does not rediscover it.

- Proposed fixes: none applied (read-only). Item 4 anomalies are
  reported for a human to confirm with a targeted re-dump/dynamic run
  before any patch is drafted; no byte-level change proposed this
  session. Standing proposals unchanged (s13 sea-floor copy, s17-20
  dims clamp).

- Exact next steps for the following session:
  1. Re-dump 0x140398360-0x1403985cc (interior loop head) and confirm
     the [rsp+0x20] inner-bound load vs the (H1-1) save slot
     ([rsp+0x2c] @0x140397e6b); if confirmed, draft (200-word) proposed
     fix: load inner bound from [rsp+0x2c]. Also confirm whether
     out+0x00 records 4..2*(W1+H1)-5 are ever filled (search stores
     to [rdi] beyond +0x180 in 397d70) - if not, alloc-vs-fill
     mismatch is live.
  2. Host+0x140 Lua damage queue drain (still open since s10; s22
     enqueue decoded): drain-side link 0x30 record -> 0x14086a4c0
     tail / callees 0x14085e920/851de0/855e20/85f6a0/5891f0; vtable
     owner of 0x140b1d218.
  3. Slot92 (+0x2e0) override bodies (only 2 text call sites
     @0x1404ac1f2, @0x1405b48cd per s21) - hand render/mesh ones to B.
  4. 49bb80 containers (B lane); 4a50f0 remaining call sites; bin
     format (G) and definition+0x58 (B); sea-floor fix coordination
     with G. Restore PROGRESS-E sessions 1-12 if transcripts surface;
     keep appending (do not overwrite).

## 2026-12-09 14:41 UTC (session 24)

- What I looked at this session: FOCUS.md, ../GOAL.md, PROGRESS-E sessions
  13-23, SYMBOLS-E/TYPES-E tails, CONFLICTS.md (E-lane: 0x140391620/16f0/19b0
  vs G, 0x1402e4360 vs J - names left as-is). Took session-23 next step 1:
  re-dumped `microprocessor_grid_build_placement_matrices 0x140397d70`
  (3583B) in full and resolved BOTH open anomalies (interior-loop bound
  + list0 alloc-vs-fill). No Ghidra/REA per FOCUS; objdump + python/pefile
  (global decode) only. New scratch in /root/stormworks-re/worker-E/:
  `e24_397d70_full.txt`, `e24_396160.txt`, `e24_396590.txt`,
  `e24_3960d0.txt` (397d70 body also in e17_397d70.txt; allocator in
  e23_alloc6290.txt). Binary SHA-256 re-verified
  d854d69835917fc538e1a47216679729d26550ac96f94fead69109d8480c86e0.
  SYMBOLS-E/TYPES-E session-24 correction blocks appended (last line wins).

- Concrete findings:

  1. **Session-23 "interior-loop overflow" REFUTED - no OOB write exists.**
     The loop at @0x140398360 is FLAT with two sequential segments, not
     nested. Saves: W1=[rsp+0x24] @0x140397e1c, H1=[rsp+0x28]
     @0x140397e2a, W1-1=[rsp+0x20] @0x140397e53, H1-1=[rsp+0x2c]
     @0x140397e6b (r13d=H1-1 also live from @0x140397e5b).
     - Segment A @0x140398360: esi=0 (record index), edi=0 (iter);
       guard `esi < [rsp+0x20]` (W1-1) @0x140398366; r13d=[rsp+0x20]
       (W1-1) @0x140398385 is the INNER bound (edi<r13d @0x1403985a9 jb
       0x1403983b0). Per iteration writes 2 records (esi+=2 via incs
       @0x140398470/@0x140398570) stride 0x80 (esi<<7 @0x140398423/
       51b) into r14=list1 (out+0x10) and r12=list4 (out+0x40), two
       rotation variants per cell (@0x140398414-455 first copy to
       [r12], @0x140398467-4a5 to [r14]; second pair @0x1403984a7-5a5).
       Segment A total = 2*(W1-1) records.
     - Segment B @0x1403985cc: r13d=[rsp+0x2c] (H1-1) @0x1403985c7;
       edi=r13d as countdown @0x1403985fc (sub $1,%rdi @0x140398810,
       jne 0x140398610); r15d starts at 1+W1 (@0x1403985b9
       `lea 1(%rcx)`, rcx=W1-1 from @0x14039801e dec) and increments
       per iteration @0x14039880d. Writes 2 records/iteration same
       targets. Segment B total = 2*(H1-1) records.
     - A+B = 2*W1+2*H1-4 = list1/list4 alloc counts (edx=ebx
       @0x140397e42/@0x140397e86). The [rsp+0x20] load @0x140398385
       is CORRECT (inner bound), not a bug. Session-23's drafted fix
       (load from [rsp+0x2c]) would BREAK the loop - do not apply.
     - r15 "clobber" @0x140398395 (`mov %rbx,%r15`, combined-matrix
       ptr for 0x14017a260) is benign: the constant 1 in r15 is dead
       after alloc setup (only sub %r15 copy-loop uses @0x140397f7b
       etc. precede it).
     - Contrast, true nested loops elsewhere are correct: list2 fill
       @0x140398890 (esi<W1-1 @0x140398930, ebx<H1-1 @0x140398929)
       exactly fills its (W1-1)*(H1-1) alloc; list5 fill @0x140398990
       (edi<W1 @0x140398b04, ebx<H1 @0x140398af9) exactly fills W1*H1.
     - Globals decoded (pefile): 0x140bb403c=0.25f, 0x140bb3f80=
       0.125f, 0x140bb5280=-1.5707963705062866 (-pi/2), 0x140bb6350=
       -0.0 sign mask, 0x140bb4640=1.0, 0x140bb4708=+pi (3.14159...),
       0x140bb4678=+pi/2. Rotation assignment (which matrix entries
       sin/cos land on) still not fully decoded; unchanged from s23.

  2. **list0 alloc-vs-fill mismatch CONFIRMED LIVE (semantic/perf, no OOB).**
     list0 (out+0x00) allocated count = 2*(W1+H1)-4 (edx=ebx fall-through
     @0x140397e32 into call @0x140397e39, rcx=rdi). Only records 0..3
     are filled: rec0 @0x140397f4c (+0x00), rec1 @0x140398077 (+0x80,
     x=(W1-1)*0.25), rec2 @0x14039819d (+0x100, x+z), rec3
     @0x1403982bb (+0x180, z only); twin fills into list3 (out+0x30,
     alloc 4) @0x140397f95/80c5/81f5/8315 are identical. No other stores
     to (%rdi) base exist (census: only these 4 + alloc lea). Records
     4..2*(W1+H1)-5 retain 0x1408c6290 init: diag-identity 1.0
     @+0/+0x28/+0x50/+0x78, zeros elsewhere (e23_alloc6290.txt) - OR
     STALE previous contents on the reuse path (see 3).
     Consumers iterate the FULL count: slot66 list0 loop
     @0x140396325-387 (`cmp [rsp+0x48]` full count, jb loop) calling
     0x1402cde20 with template def+0x1430 per record; slot87 twin
     likewise. So the tail records DO emit template geometry at the
     origin/identity placement (or stale placements on reuse) - up to
     120 wasted/duplicate corner-template instances at 32x32
     (124 allocated vs 4 filled). Whether intended (extra identity
     placements) or alloc-count reuse of ebx is unproven; template
     +0x1430 semantics (corner-only?) belong to B/J lane.

  3. **Allocator reuse path never re-initialises (`0x1408c6290`).**
     If [pair+8]==count the `je 0x1408c6344` reuse path in
     `array_alloc_80byte_records` returns immediately WITHOUT zero/diag
     init; only the realloc path (free @0x1409b6ac0 + alloc count<<7
     @0x1408c62ce via 0x1409b6adc + init @0x1408c62e3-f8) initialises.
     Interacts with finding 2: on a second build with unchanged dims,
     list0 tail records keep the PREVIOUS build's matrices (stale
     placements), not identity. Same for all 6 lists (their filled
     ranges overwrite fully, so harmless there). count==0 stores
     count 0 with NULL ptr @0x1408c62c4 (no alloc; guarded init loop).

- Proposed fixes (read-only; not applied):
  (a) **list0 alloc count 2*(W1+H1)-4 -> 4** in
      `microprocessor_grid_build_placement_matrices 0x140397d70`:
      allocate list0 (out+0x00) with count 4 instead of ebx. Effect:
      slot65 `0x1403960d0` already counts only 4 corners for this
      template ([def+0x1440] coeff x4 @0x14039613e-14d), so the
      2*(W1+H1)-4 count already disagrees with slot65's vert count by
      (2*(W1+H1)-8)*[tmpl1430+0x10] verts - the builder over-emits
      relative to the reserved count, which is itself a correctness
      smell (extract vert overflow handling @0x1404a5de0
      0xffff-check may allocate extra 0x90 elems). Cutting the alloc
      to 4 makes builder, slot65 and fill agree. Byte patch: NO spare
      bytes at @0x140397e39 (edx=ebx fall-through); inserting
      `mov $4,%edx` (ba 04 00 00 00) before the call shifts all
      following rip-relative targets - requires full relocation audit.
      Prefer a source-level fix in any reconstruction; a human must
      verify template def+0x1430 is corner-only (B/J lane) before
      applying. Risk: if the tail identity placements are load-bearing
      (e.g. a centre/corner marker mesh), removing them changes
      rendering. Do not apply blind.
  (b) REFUTED (do not apply): session-23's drafted interior-loop fix
      (inner bound from [rsp+0x2c]) - the current [rsp+0x20] load is
      correct for the flat segment-A loop; changing it would corrupt
      segment B accounting.
  Standing proposals unchanged (s13 sea-floor copy, s17-20 dims clamp).

- Exact next steps for the following session:
  1. Verify template def+0x1430 semantics (corner-only?): dump its
     0x70-stride subobj header (vert count [tmpl+0x10], groups) via the
     definition loader (J lane: `surface130` template table
     0x140cf4210+shape*0x70) or slot66's 0x1402cde20 group reads. If
     corner-only, proposed fix (a) is safe; coordinate with B/J.
     Also check slot87 (0x140396590) list0 loop bound the same way.
  2. Host+0x140 Lua damage queue drain (still open since s10; s22
     enqueue decoded): drain-side link 0x30 record -> 0x14086a4c0
     tail / callees 0x14085e920/851de0/855e20/85f6a0/5891f0; vtable
     owner of 0x140b1d218.
  3. Slot92 (+0x2e0) override bodies (only 2 text call sites
     @0x1404ac1f2, @0x1405b48cd per s21) - hand render/mesh ones to B.
  4. 49bb80 containers (B lane); 4a50f0 remaining call sites; bin
     format (G) and definition+0x58 (B); sea-floor fix coordination
     with G. Restore PROGRESS-E sessions 1-12 if transcripts surface;
     keep appending (do not overwrite).

## 2026-12-09 14:43 UTC (session 25)

- What I looked at this session: FOCUS.md, ../GOAL.md, PROGRESS-E sessions
  13-24 (tail), SYMBOLS-E/TYPES-E tails, CONFLICTS.md (E-lane conflicts
  unchanged: 0x140391620/16f0/19b0 vs G). Took session-24 next steps 1 and 2:
  (1) verified template def+0x1430 semantics (corner-only?) via the
  definition loader chain; (2) traced the host+0x140 Lua damage queue
  drain-side link through 0x14030fcb0. No Ghidra/REA per FOCUS; objdump +
  python/pefile (pdata bounds, rip-relative string census, .mesh headers)
  only. New scratch in /root/stormworks-re/worker-E/: e25_meshload.txt
  (0x14031b0e0 loader), e25_editor_meshload.txt, e25_2cdd40.txt,
  e25_30fcb0.txt. Binary SHA-256 re-verified
  d854d69835917fc538e1a47216679729d26550ac96f94fead69109d8480c86e0.
  SYMBOLS-E/TYPES-E session-25 blocks appended (last line wins).

- Concrete findings:

  1. **def+0x1430 is CORNER-only (loader-proven).** The five embedded
     a0 subobjects (stride 0xa0) are loaded by NEW function
     `vehicle_definition_load_microprocessor_meshes 0x14031b0e0`
     (634B, pdata 0x14031b0e0-0x14031b35a; gated on def byte +0x40==0
     @0x14031b10f), called from vehicle_definition_postinit
     0x14031e330 switch (type 37). Each load calls
     vehicle_definition_subobj_load_named_blob 0x1402cdd40 (J-lane name;
     type-5 mesh blob via 0x140183600, apply via 0x1402cd680 on al==0)
     with a hardcoded mesh name:
     - def+0x1430 <- meshes/component_microprocessor_corner.mesh
       (0x140b66c88) @0x14031b144-166
     - def+0x14d0 <- meshes/component_microprocessor_edge.mesh
       (0x140b66c58) @0x14031b193-1b5
     - def+0x1570 <- meshes/component_microprocessor_top_edge.mesh
       (0x140b66ce8) @0x14031b1e2-204
     - def+0x1610 <- meshes/component_microprocessor_top_corner.mesh
       (0x140b66cb8) @0x14031b231-253
     - def+0x16b0 <- meshes/component_microprocessor_top.mesh
       (0x140b66d48) @0x14031b280-2a2
     Shipped .mesh headers corroborate: corner verts u16@8=32 (DAE:
     16 verts/8 tris x2 geometries), edge 16 (8/4 x2), top_* 4 (4/2).
     Slot65 coefficients ([tmpl+0x10] vert counts, x4 for lists 0+3)
     therefore count 4 corner placements. Session-24 proposed fix (a)
     (alloc list0 count 4 instead of 2*(W1+H1)-4) is SAFE on template
     evidence: the tail records 4.. emit duplicate corner geometry at
     identity (fresh alloc via 0x1408c6290) or stale (reuse path)
     placements -- up to 120 wasted corner instances at 32x32, and
     slot65's vert reserve already disagrees with the builder by
     (2*(W1+H1)-8)*[tmpl1430+0x10] verts. A B/J eyeball is still
     recommended before applying (template semantics are loader-proven,
     but whether the duplicate corners are load-bearing decoration is
     a render-lane judgement). Byte-patch caveat from s24 stands:
     insert `mov $4,%edx` (ba 04 00 00 00) before @0x140397e39; no
     in-place spare bytes; rip-relative fixups must be rebased.

  2. **Damage-queue drain link ESTABLISHED (30fcb0 = shared 0x30-record
     hash-ring insert with holder handoff).** Decoded
     `0x14030fcb0` (692B, e25_30fcb0.txt): host object with inline rings
     at +0x98 (ptr ring: base@+0x98 cap@+0xa0 off@+0xa4 count@+0xa8)
     and +0x10 (holder ring: base@+0 cap@+8 off@+0xc count@+0x10).
     It hash-probes the +0x98 ring by (r8d,r9d,double-triple@rbx)
     match against record heads ([rec+0x00]==r8d, [rec+0x04]==r9d,
     [rec+0x08/0x0c/0x10]==query doubles); on a hit with
     [rec+0x04]==-1 it reuses/updates that record (@0x14030fed1);
     otherwise it allocs a fresh 0x30 record (0x14095ca68,
     refcount@+0x08=0, flag@+0x14=1, copies query fields) and inserts
     the ptr into the +0x98 ring (@0x14030fde3-fc, grow 0x1408e2260).
     The record is wrapped in a 0x10 holder {payload,refcount1} and
     returned via the out param (0x1408eab10 holder-assign @
     0x14030fe21/31); the caller decrements holder refcount and frees
     {payload 0x30 @0x14095c65c, holder 0x10} at zero
     (@0x14030fe49-64). This is EXACTLY the pattern in the enqueue
     tail of 0x14072ec10 (@0x14072ed76 call, @0x14072ed86-adb
     refcount-free) and in the world-tick tail drain of 0x14086a4c0
     (ptr ring at arg3+0xcd078, 0xd0-record variant with identical
     decl/free-{payload,holder} shape @0x14086b302-3f3). Conclusion:
     the 0x30 enqueue record family and the 0xd0 drain record family
     share the {holder{ptr,refcount@+8}, payload} intrusive-refcount
     convention; the specific field linking a 0x72ec10 enqueue to a
     0x86a4c0 drain pop is the holder ptr stored at record+0x18/20/28
     (copied from component+0x70/78/80, then overwritten from the
     30fcb0 result in 72ec10 @0x14072ed8e-a2). The host+0x140 object
     (component+0x10 deref +0xbaef0) is the shared registry both sides
     key on; 0x1403ca925 is the only other direct E8 caller of
     30fcb0 (mega-fn 0x1403c72c0, r9d=[r14+0x80]) and the 0x140734440
     stub (33B: rd=[rcx+0x10]+0xbaef0 -> 0x140311960) is a vtable
     shim onto the same host. Full producer->consumer lifecycle is
     now: 72ec10 enqueue (component+0x148 ring, state=-1) -> 30fcb0
     host-ring dedup/insert (host+0x98) -> holder handoff (refcounted
     {0x30 payload, 0x10 holder}) -> 86a4c0 world-tick processing
     (85e920/851de0/855e20/85f6a0/5891f0 callees) -> tail drain
     (0xd0 records, refcount-free + ring compaction). Per-role decode
     of the five callees is still open (B/D lane territory); no new
     bug claimed. Negative: vtable owner of 0x140b1d218 (the enqueue
     class) still unidentified.

- Proposed fixes: none applied (read-only). Session-24 fix (a)
  (list0 alloc count 4) is now template-evidence-backed; byte patch
  still requires a relocation audit (see finding 1). Standing
  proposals unchanged: s13 sea-floor copy, s17-20 dims clamp.

- Exact next steps for the following session:
  1. Slot92 (+0x2e0) override bodies (only 2 text call sites
     @0x1404ac1f2, @0x1405b48cd per s21) -- hand render/mesh ones to B,
     or E-lane decode if a voxel-damage body surfaces.
  2. Per-role decode of 0x14086a4c0 callees 0x14085e920/851de0/855e20/
     85f6a0/5891f0 (damage-queue tick processing); vtable owner of
     0x140b1d218. May be better split with B/D (physics/audio lanes).
  3. 49bb80 containers (B lane); 4a50f0 remaining call sites; bin
     format (G) and definition+0x58 (B); sea-floor fix coordination
     with G. Restore PROGRESS-E sessions 1-12 if transcripts surface;
     keep appending (do not overwrite).


## 2026-12-09 14:54 UTC (session 26)

- What I looked at this session: FOCUS.md, ../GOAL.md, PROGRESS-E sessions
  13-25 (tail), SYMBOLS-E/TYPES-E tails, CONFLICTS.md (E-lane conflicts
  unchanged). Took session-25 next steps 1 and 2: (1) slot92 (+0x2e0)
  override bodies / call sites; (2) 0x14086a4c0 callees + vtable owner of
  0x140b1d218. No Ghidra/REA per FOCUS; objdump + python/pefile only
  (.pdata bounds, raw byte census, factory-vtable census, COL/TD decode).
  New scratch in /root/stormworks-re/worker-E/: e26_slot92caller_4ab490.txt,
  e26_slot92caller_5b45d0.txt, e26_5b45d0_head.txt, e26_4ab490_head.txt,
  e26_slot93caller_49ba43.txt, e26_49b1f0_head.txt, e26_seat348170.txt,
  e26_slot92_bodies_calls.txt. Binary SHA-256 re-verified
  d854d69835917fc538e1a47216679729d26550ac96f94fead69109d8480c86e0.
  SYMBOLS-E/TYPES-E session-26 blocks appended (last line wins).

- Concrete findings:

  1. **Slot92 (+0x2e0) is physics-shape build, NOT voxel damage (B lane).**
     Raw byte census over .text for `call *[reg+0x2e0]` (ff90/ff91/ff92/
     ff93/ff96/ff97 + 41-prefixed r8-r15 forms) finds exactly the two
     known sites and no others: @0x1404ac1f2 and @0x1405b48cd. The sibling
     `call *[rax+0x2e8]` (slot93) has exactly two sites too:
     @0x14049ba43, @0x1405b4772 (the latter inside the same getDial body).
     - Caller A `vehicle_body_build_physics_shapes 0x1404ab490`
       (3538B fragmented, sole E8 caller @0x1404aaf46): builds the body
       float matrix from body+0x2c8..0x304 via 0x14017a260
       @0x1404ab514-64c, fetches/creates the compound shape at
       [body+0x718] (0x1401a6b20 @0x1404ac153, [shape+0xc0]=&body+0x260
       @0x1404ac15f-166), then per component in the body+0x408 ring
       (count+0x418) calls slot92(comp, arg2, [body+0x718], &body+0x720)
       @0x1404ac1f2 when the guard passes: `[def+0x2b8]&1` @0x1404ac19f
       OR slot45 (+0x168) != 0 @0x1404ac1ae OR slot22 (+0xb0) != 0
       @0x1404ac1bf OR slot52 (+0x1a0) != 0 @0x1404ac1d0 (each zero
       falls through to the skip at @0x1404ac1f8). This is the Bullet
       compound-shape population pass; G already named the helpers
       (0x1401a5b10 mm_physics_compound_shape_create, stored at
       [veh+0x718] by this fn @0x1404ab77f per SYMBOLS-G). No voxel
       damage, no mesh rebuild in this pass.
     - Caller B `c_lua_state_get_dial_impl 0x1405b45d0` (909B, zero E8
       callers, zero qword refs - Lua C-function entry): reads Lua arg1
       (idx 0xfff0b9d7) via 0x140097910; on the 2-arg-table path
       @0x1405b467a it fetches table fields 1/2/3/4, packs
       {-0x20,+0x00;-0x1c,+0x04;-0x18,+0x08} @0x1405b48b8-c0 and calls
       slot92([obj+8], lua_state, field1, &pack) @0x1405b48cd; the
       other path calls slot93 @0x1405b4772. String "getDial"
       @0x140b9ece0 is pushed @0x1405b47a6. Lua/getDial lane (G/I).
     - Factory census (65 vtables, e4_factory_map2, re-derived this
       session): slot92 = stub 0x14008fce0 (ret, no .pdata) x47,
       overrides x15: door/door_manual_sliding 0x1403d9880,
       door_dock/door_manual 0x1403db420, seat 0x140348170 (fragmented:
       pdata head 69B @0x140348170-1b5, body continues past
       @0x14034866a), force_emitter 0x14033e5b0, wheel 0x1403a7730,
       wheel_advanced 0x1403abcf0, jet_engine 0x1403566a0,
       logic_gate 0x1403c6800 (fragmented, head cmp $0x3a @def+0xe70),
       magall 0x1403e02b0, train 0x140405ad0 (fragmented),
       ski 0x140423740, rx 0x140435840, solid_rocket 0x14043cf90,
       steam 0x1404146a0. First-pass call census of the large bodies
       (e26_slot92_bodies_calls.txt) shows only matrix helpers
       (0x14017a260/0x14017a9a0/0x1401773a0), physics ctors
       (0x1401a4d30/0x1401a6b20/0x1401a5b10), Bullet import thunk
       [0x140cc36d8] and sin/cos - no E-lane damage/rebuild callees.
       Per-body decode handed to worker B (physics lane) per FOCUS;
       E-lane has no remaining slot92 work.
     - Truncated-vtable artefacts (not real slots): block id0 vt
       0x140b684f8 ends at slot87 (slot88-92 = 0, slot93+ =
       0x100000001 packed shorts); basic id9 vt 0x140b09a60 ends at
       slot87 (slot88+ = "Anchovy/scuba/Crabs..." string bytes). Both
       classes therefore cannot be reached by the +0x2e0 call without
       the guard excluding them (their slot45/22/52 are all the
       return-null stub 0x14008fcf0 and slot92 itself is null/garbage);
       whether [def+0x2b8]&1 can be set for those defs is a B-lane
       check - recorded here so nobody "fixes" the nulls.
     - Slot93 sibling: `vehicle_body_door_audio_and_slot93_pass`
       fragment head 0x14049b9a0-0x14049bb76 (in containing fn
       0x14049b1f0, door-open strings @0x140b85390/418) loops the
       +0x408 ring with the same guard shape and calls
       slot93(comp, arg3) @0x14049ba43. Census: stub x46, overrides
       x15 (jet/rocket/steam share 0x140357490). Also B/D lane.

  2. **Vtable owner of 0x140b1d218 RESOLVED (session-22 note corrected).**
     0x140b1d218 is slot30 of `c_script_operators` vtable at
     0x140b1d128 (151 text qwords to 0x140b1d5e0; COL* at vt-8 =
     0x140bd4cd8, sig=1 off=0 cd=0, TD RVA 0xcd4b48 -> 0x140cd4b48
     ".?AUc_script_operators@@"). slot31 @0x140b1d220 =
     0x14072ec10 (the enqueue), slot30 @0x140b1d218 = 0x14072d690.
     Session-22's "vtable at 0x140b1d218, no RTTI" was wrong (it read
     the slot address as the vtable base). G/E already had the correct
     base (SYMBOLS-G:100-101, SYMBOLS-E:142/151 slots 64/145). 72ec10
     is renamed `c_script_operators::enqueue_damage_result` in
     SYMBOLS-E (last line wins). Correction to session-22/25 reading:
     72ec10's `this` is the c_script_operators object; the host object
     is [this+0x10] (add 0xbaef0 @0x14072ed5f), and the enqueue writes
     go to the *found* world elem's +0x148 queue (rbx from the [this+0x10]
     ring search @0x14072ec56-68), not to a component queue on `this`.
     Neighbouring shims confirm the host-relative convention:
     slot80 (+0x280) 0x140734440 -> 0x140311960 ([this+0x10]+0xbaef0),
     slot81 (+0x288) 0x140734470 -> 0x140312a90 terrain_heightfield_get
     ([this+0x10]+0xbb3f0, B's name). The "host+0x140 Lua damage queue"
     is the [this+0x10] world object's +0xbaef0-region registry reached
     via 0x14030fcb0; the per-elem +0x148 ring is the staging queue.

  3. **0x14086a4c0 callees reconfirmed from own dump (no new E-lane work).**
     `game_state_fixed_step 0x14086a4c0` (10970B, dump e8_86a4c0.txt)
     call order re-verified line-by-line this session:
     0x14085e920 @0x14086ab1d -> 0x140851de0 @0x14086ab2b ->
     per-elem 0x140855e20 over ring game+0xce308 @0x14086ab6a ->
     ring clear 0x14089d3a0 @0x14086ab82 -> 0x140868620 @0x14086ab9a ->
     per-elem 0x14085f6a0 over ring game+0xce2f0 @0x14086ad53 ->
     0x1407425a0 @0x14086adff / tile gate @0x14086ae09 ->
     0x1405891f0 @0x14086af7c -> 0x1407425a0 @0x14086b044 ->
     cd078 tail drain @0x14086b2c5+ (holder {0xd0 payload} refcount-free
     @0x14086b302-3f3). A/B/D/F/G/K have already per-role decoded all
     five callees as network code (state applier / host peer drain /
     client-request applier / event dispatcher / tile pass-through);
     E's only remaining interest is the cd078 drain tail, already
     characterised in s22/s25. No new bug claimed; the
     producer->consumer link stays as s25 finding 2 stated it
     (holder ptr at 0x30-record +0x18/20/28). This closes the
     "per-role decode" next-step: nothing E-lane remains in
     85e920/851de0/855e20/85f6a0/5891f0 - they are netcode/tile code,
     owned by A/G/I. Coordination note only; do not re-open.

- Proposed fixes: none applied (read-only). No new patch proposed this
  session. Standing proposals unchanged: s13 sea-floor copy, s17-20 dims
  clamp, s24/s25 list0 alloc count 4 (template-evidence-backed, still
  needs B/J eyeball + relocation audit before any byte patch).

- Exact next steps for the following session:
  1. E-lane is now clear of slot92 and the 86a4c0 callees (both handed
     off / closed above). Remaining E-lane queue:
     (a) 49bb80 containers beyond the slot93 pass fragment decoded
     here (0x14049b1f0 body: door-audio string build + ring walks) -
     B lane per FOCUS, E only if a voxel-damage body surfaces;
     (b) 4a50f0 remaining call sites (s21: only 2 text sites for a
     sibling slot; census the +0x2e8/+0x2d0 neighbours the same way
     if touched);
     (c) definition+0x58 (B) / bin format (G) / sea-floor fix
     coordination with G - E contributes the s13 copy-site evidence
     only.
  2. If slot93 bodies are revisited: per-body decode of the 15
     overrides (jet/rocket/steam share 0x140357490) - audio lane (D)
     owns the door-audio strings; B owns the physics shapes. E should
     not spend a session here.
  3. Restore PROGRESS-E sessions 1-12 if transcripts surface; keep
     appending (do not overwrite).

## 2026-12-09 14:59 UTC (session 27)

- What I looked at this session: FOCUS.md, ../GOAL.md, PROGRESS-E sessions
  13-26, SYMBOLS-E/TYPES-E tails, CONFLICTS.md (E-lane conflicts unchanged).
  Took the oldest open E-lane item: host+0x140 Lua damage queue drain
  (producer `c_script_operators::add_damage_to_vehicle 0x1407330e0`
  decoded s9; consumer unfound since s9). No Ghidra/REA per FOCUS;
  objdump + python/pefile (.pdata bounds, E8 caller census, vtable/
  jump-table parse) only. New scratch in /root/stormworks-re/worker-E/:
  e27_consumer_scan.txt, e27_790850.txt, e27_2224d0.txt, e27_22ed40.txt,
  e27_case35.txt, e27_8b37a0.txt, e27_733560.txt, e27_735360.txt,
  e27_86c79b_ctx.txt, e27_152310.txt, e27_7778a0.txt, e27_72_74.txt,
  e27_70_80.txt, e27_072_07a.txt. Binary SHA-256 re-verified
  d854d69835917fc538e1a47216679729d26550ac96f94fead69109d8480c86e0.
  SYMBOLS-E/TYPES-E session-27 blocks appended (last line wins).

- Concrete findings:

  1. **SECOND PRODUCER FOUND: dispatch type-45 case in
     `dispatch_game_to_logic_event 0x140790850` (G's name) enqueues into
     the same host+0x140 ring.** Jump table 0x140794460 idx44 (type 45)
     -> 0x140790f26. The case loops a script-VM container at
     host+0x6398 (cap+0x63a0, off+0x63a4, size+0x63a8; divl
     @0x140790f66), transforms a point through the body matrix
     (0x140178d90 @0x140791215 + double mulsd chain
     @0x14079121a-12a4), then appends a 48B record via the identical
     inline pattern (lea host+0x140 @0x140791191, grow 0x1408e5280
     @0x1407911b6, div by cap, lea (slot,slot,2)+shl4 @0x1407911d3-d7):
     [+0]=r13d(body idx), [+0xc]=0.5f (0x3f000000 @0x1407911f8),
     [+0x10]=1000.0f (0x447a0000 @0x1407911f1), [+0x14/18/1c]=world
     floats @0x14079129a-a4, [+4]=[rsi+4], [+8]=[rsi+8] @0x1407912ac-b2,
     [+0x2c]=r13b @0x1407911ed. Radius/damage here are CONSTANTS, unlike
     the Lua path. So the ring is fed by both Lua addDamage (slot64)
     and the logic-event dispatch type 45; any drain must handle both
     record flavours (they share the layout but not the +0xc/+0x10
     meaning proven identical beyond the float slots).

  2. **Network damage event fully mapped (tag 0x35, NOT the queue).**
     `c_server_to_client_event_add_vehicle_damage` (vt 0x140b83960,
     COL 0x140bed6b8, slot0 serialize 0x1402224d0): payload 0x30 alloc,
     tag 0x35 @+8. Serialize field order: +0x10 int, +0x14 int,
     +0x18 double, +0x20 int, +0x24 int, +0x28 int, +0x2c byte(==1 test
     @0x140222608). Alloc sites: factory 0x140228c00 @0x14022a5b4
     (tag 0x35) and builder `0x14022ec40` @0x14022ec5e (callers
     0x1405995c1 in 0x1405991e0, 0x14059afde in 0x14059a5f0 - Lua/install
     lane). NOTE `0x14022ed40` is a DIFFERENT builder (tag 0x68, 0x40
     alloc, qword copies) called from 855e20 @0x140859295 - do not
     confuse. Dispatcher case 0x35 (jump table 0x1408682bc idx52 ->
     0x140863bfb) resolves vehicle via 0x14054c8a0, gates via
     0x1405493d0, builds a body ptr (0x1408bac00), optionally calls
     0x1404a19d0 when [+0x2c]!=0, then calls applier `0x1404a1bf0`
     @0x140863cd2 with (body, r14, &payload+0x18, host+0x40,
     host+0x16a50, stack args from payload +0x10/+0x14/+0x24/+0x28/
     +0x2c/+0x2d). 0x1404a1bf0 tail-calls register-damaged
     0x1404a5410 @0x1404a2d31 (verified). This is the REMOTE damage
     path; it does not read host+0x140 (no +0x140/+0x150 ring access
     in the case block - verified full dump e27_case35.txt).

  3. **Generic 48B container helpers decoded (supporting).**
     `0x1408b37a0` = append-zeroed 48B elem to an e_hash_container-
     shaped header {buckets@+0, cap@+8, off@+0xc, size@+0x10}:
     grow 0x1408e5280 (min 0x20), slot=(off-1+newsize)%cap via div,
     elem=base+(slot*3<<4), zeroes [+0]dword, [+0x14/+0x1c/+0x24]qwords,
     [+0x2c]byte. Sole E8 caller @0x14085ca9c in 855e20 with
     rcx=r15+0x12200 (STACK-LOCAL container, not host+0x140) - 855e20
     builds a per-call local 48B queue and fills [+0x10]=[rsi+0x40],
     [+0xc]=min(dmg/2000,4.0) shape, world via 0x140175530 chain.
     `0x1408b3810` = remove-at-index for PTR containers (8B elems,
     divl 0x8) - NOT this queue. `0x1408b38d0` = clear-loop helper;
     its callers (5e8ad0/5e9820/732140/89b730/8b3950/928930) do not pass
     host+0x140 in the windows checked.

  4. **CONSUMER NOT FOUND (negative result, bounded).** Exhaustive
     searches this session found NO function that reads host+0x140
     as a 48B ring and applies damage:
     - 417 fns touch both +0x140 and +0x150 disp32; 44 touch all four
       header disps (140/148/14c/150) in-body (list in
       e27_consumer_scan.txt); 20 also have div+stride;
     - cap-divide proximity (mov [R+0x148] then div within 8 insns)
       eliminates all but 3, all pointer-field uses;
     - host-via-+0x10 filter ([X+0x10] load feeding a +0x140 user)
       leaves only producer 7330e0, 0x140152310 (stack-local false
       positive, verified e27_152310.txt), 855e20 (no ring walk);
     - 0x4cb0/0x4cc0 (host vehicle container) intersection with the
       44-set = {7330e0 producer, 790850 type45 producer} only;
     - E8 callers of apply path 0x1404a2de0 = {repair branch
       7334d2, repair event 77ae1f} only; callers of applier
       0x1404a1bf0 = {case35 863cd2, internal 4a18d2} only;
     - c_script_operators slots 60-65 neighbours checked
       (733530/3540/3550 are host+0xbbb28/2c getters/setters;
       733560 is string/event plumbing, no +0x140 use);
       slot72 0x140735360 reads [rbx+0x148]/[rbx+0x150] as POINTERS
       (cmp vs ptr regs @0x1407355a2/b7,679), not a ring;
     - 851de0 r15+0x140 is the event-owner ptr field (s8 TYPES-E
       e_event_owner_partial +0x140), written @0x140852816 - not the
       queue;
     - 855e20 has no divl by [.+0x148] (divs are r14d=stack-container
       cap and 0xcd038=host-tile hash).
     Either the drain walks the ring WITHOUT a cap-divide (e.g.
     bucket-linear scan by size only, or via the generic clear helper
     with a pre-loaded cap), or it is reached only via vtable dispatch
     with the container passed indirectly. Do not re-run the disp32
     census; next attempt needs Ghidra xref on host+0x140 field or
     dynamic watchpoint.

- Proposed fixes: none applied (read-only). No new patch proposed.
  Perf note (no change without counts): two producers append to the
  ring with no observed consumer in static analysis - if the drain
  truly is missing/infrequent, the ring grows unboundedly under
  Lua addDamage spam (grow doubles cap; no shrink on the producer
  path). Flagged for a human to confirm with a runtime trace before
  treating this as a leak; the helpers in finding 3 show the intended
  append/clear discipline exists elsewhere.

- Exact next steps for the following session:
  1. Host+0x140 drain (continued): Ghidra-worker task - xref the
     host+0x140 FIELD (not disp32 census) from [c_script_operators+0x10]
     objects, or a Wine/watchpoint trace on host+0x150 size writes.
     Candidates already excluded: 7330e0/790850 (producers),
     851de0/855e20/85f6a0/85e920 (netcode, s26), 4a1bf0/4a2de0
     applicators (remote/repair only), script-ops slots 60-65/72.
  2. Local 48B queue in 855e20 @0x14085ca9c: find its drain (it must
     feed tag-0x35 events or 4a1bf0 within the same fn) - may reveal
     the generic drain pattern used for host+0x140 too.
  3. Still open: 49bb80 containers (B lane); 4a50f0 remaining call
     sites; bin format (G) and definition+0x58 (B); sea-floor fix
     (s13) coordination with G; dims clamp (s17-20) and list0 alloc
     (s24/25) still pending human review. Restore PROGRESS-E sessions
     1-12 if transcripts surface; keep appending (do not overwrite).

## 2026-12-09 15:02 UTC (session 28)

- What I looked at this session: FOCUS.md, ../GOAL.md, PROGRESS-E sessions
  13-27 (tail), SYMBOLS-E/TYPES-E tails, CONFLICTS.md (E-lane conflicts
  unchanged). Took session-27 next step 2: the 48B queue appended at
  @0x14085ca9c in `0x140855e20` - find its drain. No Ghidra/REA per FOCUS;
  objdump + python/pefile (.pdata bounds, raw disp32 census, E8 caller
  census, jump-table parse, global float decode) only. New scratch in
  /root/stormworks-re/worker-E/: e28_855e20_head.txt, e28_855e20_queue.txt,
  e28_855e20_tail.txt, e28_8b37a0_38d0.txt, e28_8b3950.txt, e28_7330e0.txt,
  e28_86a4c0_855call.txt, e28_fulltext.txt (full .text dump, reused below).
  Binary SHA-256 re-verified
  d854d69835917fc538e1a47216679729d26550ac96f94fead69109d8480c86e0.
  SYMBOLS-E/TYPES-E session-28 blocks appended (last line wins).

- Concrete findings:

  1. **CORRECTION (supersedes s27 finding 3 queue ownership): the 855e20
     queue is a persistent host field, NOT stack-local.** In
     `0x140855e20` (pdata 0x140855e20-0x14085e91c), `r15 = rcx` (arg1)
     @0x140855ec0 (`mov %rdx,%r14 / mov %rcx,%r15`), and the append is
     `lea 0x12200(%r15),%rcx` @0x14085ca95 -> `call 0x1408b37a0`
     @0x14085ca9c, the function's SOLE E8 caller of the 48B appender
     (def+0x12200 test E8 census; rcx = game-state object +0x12200).
     The frame is 0x1918+ bytes (rbp = rsp-0x1788 @0x140855e2d) so the
     field cannot be frame storage; s27's "stack-local container,
     not host+0x140" is wrong on ownership (it IS a host field -
     just a different host offset than the Lua queue). Sole E8 caller
     of 855e20 itself is game_state_fixed_step 0x14086a4c0 @0x14086ab6a
     (rcx=rbx game state, rdx=rsi, r8=rdi, r9=ring elem @0x14086ab5d-6a),
     i.e. 855e20 runs once per ce308-ring element per fixed step with
     the SAME rcx host each time, so appends accumulate across ticks.
     Neighbour host fields in the same object: +0x12248 container
     (`lea 0x12248(%r15)` x15 in 855e20 + x2 in 86a4c0, feeding
     0x1405d3b40/0x1405d3c30), +0x16a50 vehicle container (lookup at
     @0x14085ca2d-37 via 0x14054c8a0, same helper the s27 tag-0x35
     dispatcher case uses), +0x18438 (546e20 at @0x14085cd0e).

  2. **855e20 tag-99 case decoded; append does NOT feed tag-0x35/4a1bf0
     in-function (both ABSENT).** 855e20 dispatch: rsi = event record
     from 0x1408af670 @0x140855f7f-84; tag = [rsi+8]-1 must be <= 0x6f
     (tags 1..0x70) else default @0x140855f8b-93; base 0x140000000,
     jt at 0x14085e75c. The append case is jt[98] = tag 99 ->
     0x14085c99e. Case body: resolves vehicle via host+0x16a50
     (0x14054c8a0 @0x14085ca37, gate 0x1405493d0 @0x14085ca55, body
     index via 0x1408bac00 @0x14085ca8d), then appends: [+0x10] =
     [rsi+0x40] damage f32 @0x14085caa4-a9, [+0xc] = min([rsi+0x40]/
     2000.0f, 4.0f) @0x14085caae-c3 (divisor global 0x140bb4cfc =
     2000.0f, cap global 0x140bb4908 = 4.0f, clamp via 0x1408f26c0
     @0x14085cabe; s27's "min(dmg/2000,4.0) shape" confirmed), world
     floats via 0x14019b420/0x140178d90/0x14017a110/0x1401761d0/
     0x140175530 chain @0x14085cac8-cb0f into [+0x14/+0x18/+0x1c],
     [+4]=[r14+4], [+8]=[r14+8] @0x14085cb14-1f, elem byte [+0x2c]=0
     (zeroed by appender). Control flow after the fill is a plain
     `jmp 0x14085d76a` @0x14085cb22 -> loop continue @0x14085d772
     (inc counter @0x14085d778, `jmp 0x140855f54` @0x14085d797): NO
     per-element drain, no 0x14022ec40 (tag-0x35 builder) call, no
     0x1404a1bf0/0x1404a5410 call anywhere in 855e20 (grep of full
     function dump e8_855e20.txt: zero hits). So session-27 next
     step 2's hypothesis ("it must feed tag-0x35 or 4a1bf0 within
     the same fn") is REFUTED - records leave the loop unread in
     this function.

  3. **HOST+0x12200 DRAIN NOT FOUND in static text (bounded negative,
     TWO queues now).** Raw disp32 census over .text (little-endian
     bytes `00 22 01 00`): 0x12200 appears 5x - @0x140020f25/4a are
     stack-relative immediates in an unrelated fn (0x140001da0 owner,
     `lea 0x12200(%rsp)` copies), @0x1405075eb/@0x140509c2e are the
     immediate `0x122` in movl stores inside 0x1404fb7b0 (false
     positives), and @0x14085ca94 is the one true field use above.
     0x12208 and 0x1220c (cap/off header fields) have ZERO raw hits;
     0x12210 appears only as the same stack immediates. Objump text
     grep agrees: `lea 0x12200(%r15)` is the ONLY host+0x12200 address
     taken in the image; no `mov ...0x12200/08/0c/10(%reg)` neighbours
     exist. Therefore the drain, if any, cannot address the header
     by disp32 - it must receive the container pointer indirectly
     (arg-passing from a holder) or walk buckets directly. This is
     the SAME shape as the host+0x140 puzzle (s27 finding 4), now
     with a second instance. Do not re-run the disp32 census for
     either queue.

  4. **`0x1408b38d0` is a POINTER-container clear - NOT a 48B drain
     (bounds the generic-helper hypothesis).** Despite sitting next
     to the 48B appender, 0x1408b38d0 (127B) walks size@+0x10 elems
     as 8-byte pointers (`mov (%rax,%rdx,8),%rcx` @0x1408b38fd,
     `divl 0x8(%rbx)` @0x1408b38f7, calls 0x1408dd8f0 per elem
     @0x1408b3906) then frees buckets - it would corrupt a 48B ring
     if ever passed one, so it is NOT the drain for either queue and
     its 6 E8 callers (0x1405e9741 in 0x1405e8ad0, 0x1405ea8b in
     0x1405e9820, 0x140732e7f in 0x140732140 - all `lea -0x30(%rbp)/
     -0x50(%rbp)` stack-local ptr containers; 0x14089b7b4 in
     0x14089b730 with rcx from `lea 0xbb5a8(%rdi)` @0x14089b7a6, a
     HOST ptr container at +0xbb5a8 which is cleared the same way;
     0x1408b395d self-call from 0x1408b3950 wrapper; 0x140928cd4 in
     0x140928930) never pass +0x12200 or +0x140 (verified each call
     site's rcx setup). The 48B appender 0x1408b37a0 likewise has
     exactly ONE E8 caller (855e20 @0x14085ca9c) and no remove/clear
     sibling in its neighbourhood (0x1408b3810 is the ptr-remove,
     callers @0x1405e12d1/@0x1405e176c in 0x1405ddc50 only;
     0x1408b3950 has zero E8 callers, indirect only). The intended
     48B drain discipline seen in s27 finding 3 therefore has no
     matching static callee in either queue's case.

  5. **CORRECTION (supersedes s27's host+0x140 framing): the Lua
     producer's ring is `[script_ops+0x10]+0x140`, and that object
     is the SPATIAL-TREE host, not a bare damage queue.** Producer
     0x1407330e0: `rbx = [rcx+0x10]` @0x1407330f3, header reads
     [rbx+0x148/14c/150], `lea 0x140(%rbx)` @0x140733249, grow
     0x1408e5280 @0x140733253, elem = [rbx+0x140] + slot*48
     @0x1407332b4 - same {buckets,cap,off,size} 48B header as
     +0x12200. That SAME object is the r8 host of B's
     `spatial_ring_accumulate_nearest 0x140311c90` (pdata
     0x140311c90-0x140311f0a), which does
     `lea 0x140(%r8),%r9` + `lea 0x140(%r15),%rcx` @0x140311ce4-cf3
     then `call 0x1408e7790` (recursive double-box overlap test,
     @0x1408e77a6-78ae) and `call 0x1408cbdc0` @0x140311e78 to INSERT
     0x28 nodes into the +0x140/+0x128 rings - i.e. +0x140 is a
     spatial BVH/octree root whose buckets hold 0x28 spatial nodes,
     and the 48B damage records are being appended into the SAME
     bucket array namespace. 311c90's E8 callers are
     vehicle_body_water_terrain_tick @0x14048f729/@0x14048f750 and
     @0x140420ce5 - terrain/water lane (B). Whether the spatial
     walker ever descends INTO the 48B damage records (stride
     mismatch: walker reads 8B ptrs at [r9+rdx*8] @0x140311d38,
     damage appender writes 48B elems) is UNRESOLVED here - flagged
     for B (spatial lane) with the exact sites; E claims no bug.
     This refutes s27's "two producers append with no consumer ->
     unbounded growth" reading: the +0x140 buckets are routinely
     walked/inserted by the spatial code, so growth is not
     evidence of a leak by itself. (The drain question for the
     48B *records* - who reads [+0xc]/[+0x10]/world floats and
     applies 0x1404a5410-equivalent damage - remains open; the
     spatial walker reads [+0x38] node ptrs, not damage fields.)

  6. **Perf note (no patch):** both 48B queues grow via 0x1408e5280
     (doubling, min 0x20) on append with no static shrink/remove
     path found; if a runtime trace shows size@+0x150 / host+0x12210
     monotonic under Lua addDamage / tag-99 spam, the fix is a
     drain in the owning tick (855e20 loop tail for +0x12200;
     48d5b0-family tick for +0x140) - but do NOT draft bytes until
     the consumer is found; the ptr-clear helpers above must not
     be wired to 48B rings (stride corruption, finding 4).

- Proposed fixes: none applied (read-only). No new patch proposed.
  Standing proposals unchanged: s13 sea-floor copy, s17-20 dims
  clamp, s24/s25 list0 alloc count 4 (template-evidence-backed, still
  needs B/J eyeball + relocation audit). Session-27's "flagged leak"
  is downgraded per finding 5.

- Exact next steps for the following session:
  1. B-lane handoff (spatial): determine whether
     `spatial_ring_accumulate_nearest 0x140311c90` /
     `0x1408e7790` / `0x1408cbdc0` ever interpret bucket entries
     written by the 48B appenders at +0x140/+0x12200 (damage fields
     [+0xc]/[+0x10]/[+0x14..]) as spatial nodes ([+0x38] ptrs,
     doubles @+0..+0x28), or whether buckets are disjoint by
     capacity/offset. If disjoint, the 48B drain is elsewhere.
  2. Ghidra-worker task (either queue): xref the FIELD from a
     Ghidra database (host+0x140 via [script_ops+0x10], host+0x12200
     via game-state rcx) - disp32 census is exhausted for both
     (findings 3/5). Dynamic alternative: Wine watchpoint on
     [+0x150]/[+0x12210] size writes during a tag-99 event.
  3. Still open: 49bb80 containers (B lane); 4a50f0 remaining call
     sites; bin format (G) and definition+0x58 (B); sea-floor fix
     (s13) coordination with G; dims clamp (s17-20) and list0 alloc
     (s24/25) still pending human review. Restore PROGRESS-E sessions
     1-12 if transcripts surface; keep appending (do not overwrite).

## 2026-12-09 15:05 UTC (session 29)

- What I looked at this session: FOCUS.md, ../GOAL.md, PROGRESS-E sessions
  13-28 (tail), SYMBOLS-E/TYPES-E tails, CONFLICTS.md (E-lane conflicts
  unchanged: 0x14008fcf0, 0x1400e7cc0, 0x1401e74e0, 0x140855e20). Took
  session-28 next steps 1+2: (1) B-lane spatial-disjointness question
  for host+0x140 / 0x140311c90 / 0x1408e7790 / 0x1408cbdc0; (2) the
  48B-record drain for host+0x140 (and re-check host+0x12200). No
  Ghidra/REA per FOCUS; objdump + python/pefile (.pdata bounds, raw
  E8 census, vtable/JT parse, full-text stride scan over
  e28_fulltext.txt) only. New scratch in
  /root/stormworks-re/worker-E/: e29_311c90.txt, e29_311f10.txt /
  e29_311f10_v2.txt, e29_8e7790.txt, e29_8cbdc0.txt, e29_7330e0_full.txt,
  e29_7330e0_tail.txt, e29_48f6a0_800.txt, e29_48e700.txt,
  e29_48e74a_ctx.txt, e29_48d5b0_full.txt, e29_8ea500.txt,
  e29_8f0840.txt, e29_8f0920.txt, e29_8e73a0.txt, e29_49a1f0.txt,
  e29_49a390_ctor.txt, e29_4bd460_submit.txt, e29_4bd6f0_tail.txt,
  e29_5ebd20.txt / e29_5ebd20_head.txt / e29_5ebd20_a.txt,
  e29_5ee800_ctx.txt, e29_22eb20.txt, e29_22ec40.txt,
  e29_2222b0_tag34ser.txt, e29_case34.txt, e29_563865_ctx.txt,
  e29_7462cb_ctx.txt, e29_4a36e0.txt, e29_72d690_slot30.txt,
  e29_310b89_ctx.txt, e29_420_wide.txt, e29_420ce5_ctx.txt,
  e29_8ea440.txt. Binary SHA-256 re-verified
  d854d69835917fc538e1a47216679729d26550ac96f94fead69109d8480c86e0.
  SYMBOLS-E/TYPES-E session-29 blocks appended (last line wins);
  REJECTED.txt line for 0x140790f26 fixed by re-homing the symbol to
  the proven entry 0x140790850.

- Concrete findings:

  1. **HOST+0x140 DRAIN FOUND: `world_tick_all_systems 0x1405ebd20`
     (G-lane name, SYMBOLS-G) fan-outs every record as a tag-0x34
     network event, then frees+zeroes the ring.** Sole E8 caller
     world_simulation_step_dispatch 0x1407425a0 @0x1407462cb
     (rcx=[r15] world @0x1407462c8, timestep float stack arg
     @0x14074629b-a9). Drain block @0x1405eeb79 inside 5ebd20:
     `cmpb $0x0,0x140cef64f / je 0x1405ef155` (multiplayer/host gate -
     if clear, NO drain and NO free this tick; records accumulate);
     outer loop r14 < [world+0x150] @0x1405eeb8c-96, slot via
     `divl [world+0x148] @0x1405eeba8`, elem =
     [world+0x140] + (slot*3<<4) @0x1405eebaf-b7 (stride-48, the
     producer layout from s27/s28); per elem an INNER loop over all
     peers (r12 = stack arg [rbp+0x2e0] of 5ebd20, peer ring
     {buckets@[+0x1c0] cap@[+0x1c8] off@[+0x1cc] size@[+0x1d0]}):
     edi < [peers+0x1d0] @0x1405eebd0, divl [peers+0x1c8]
     @0x1405eebe8, peer = [peers+0x1c0][slot] @0x1405eebf8,
     out-ring rcx = [[peer]+0x108]+0x18 @0x1405ebfc-03, then
     `call 0x14022eb20 @0x1405eec39` with edx=[elem+0x00],
     r8d=[elem+0x04], r9d=[elem+0x08], stack [rsp+0x20]=&elem+0x14,
     [rsp+0x28]=&elem+0x20, [rsp+0x30]=[elem+0x10]f (damage),
     [rsp+0x38]=[elem+0x2c]b (flag), [rsp+0x40]=[elem+0xc]f (radius).
     After all elems: `free([world+0x140]) 0x1409b6ac0 @0x1405eec5e`,
     zero buckets/cap/off @0x1405eec66-74. This REFUTES s27/s28's
     "no consumer / unbounded growth" reading for host+0x140: the
     queue is drained every world tick (when the gate byte is set)
     by construction. The gate byte 0x140cef64f has ~400 readers
     image-wide; its setter is at 0x140846575 (`movb $1`) among
     others - single-player vs host replication toggle, G/A lane.

  2. **Tag-0x34 is a DISTINCT damage flavour from tag-0x35 (s27).**
     Builder `0x14022eb20` (2 E8 callers: drain @0x1405eec39 +
     explosion path @0x140563865): alloc 0x40, tag 0x34 @+8
     @0x14022eb50, vt 0x140baf030 @0x14022eb5a; payload +0x10=edx,
     +0x14=r8d, +0x18=r9d, +0x1c/20/24 = world_a dwords,
     +0x28/2c/30 = world_b dwords, +0x34 = damage f32,
     +0x38 = flag byte, +0x3c = radius f32; ptr-ring push (grow
     0x1408e2260 @0x14022ec00). Serialize slot0 `0x1402222b0`
     (COL* 0x140bf1620 @vt-8): order +0x10 int, +0x14 int, +0x18 int,
     +0x1c double + +0x24 int (12B group), +0x28 double + +0x30 int,
     +0x34 float, +0x38 byte (==1 test @0x140222436), +0x3c float.
     Dispatcher case 0x34 (JT 0x1408682bc idx51 -> 0x140863b69):
     resolve vehicle via host+0x16a50 ([payload+0x14] @0x140863b70),
     gate 0x1405493d0 @0x140863b87, body-count bounds check
     [payload+0x18] vs [[vehicle+8]] @0x140863ba5-aa, body ptr via
     0x1408bac00 @0x140863bc1, then LOCAL applier `0x1404a36e0`
     @0x140863bf1 (NOT the tag-0x35 applier 0x1404a1bf0 @0x140863cd2
     in case idx52 -> 0x140863bfb). 0x1404a36e0 (218B) only ENQUEUES
     a 0x28 record into the body+0x238 ring (lea @0x1404a36ef, grow
     0x1408e1290 @0x1404a3720, div @0x1404a3745): [+0]=idx,
     [+4/+8/+0xc]=world_a, [+0x10/14/18]=world_b, [+0x1c]=radius,
     [+0x20]=damage, [+0x24]=flag. Downstream body+0x238 consumer
     is B lane (not decoded here). So Lua/type45 damage flows:
     host+0x140 ring -> per-peer tag34 events -> remote
     0x1404a36e0 -> body+0x238 ring. Tag35 (0x14022ec40 builder,
     case52 -> 0x1404a1bf0 -> 0x1404a5410) is the separate
     vehicle-damage path from s27; do not conflate.

  3. **S28 STRIDE-COLLISION QUESTION RESOLVED: the spatial host and
     the damage host are DIFFERENT objects.** `spatial_ring_
     accumulate_nearest 0x140311c90` (B-lane name) callers:
     vehicle_body_water_terrain_tick 0x14048d5b0 @0x14048f729 /
     @0x14048f750 (r8 = r12 = [rbp-0x20] = rdx arg2 of the tick,
     saved @0x14048d645, reloaded @0x14048f0c1/@0x14048f329; rcx =
     lea [rsp+0x70] stack box @0x14048f724) and 0x140420ce5
     (r8=rdi @0x140420cdd, rcx=lea [rsp+0x60] @0x140420ce0). The
     tick's arg2 is `threaded_tick_task+0xd0` (run @0x14049a1f0:
     rdx=[rbx+0xd0] @0x14049a21c -> 0x14048d5b0 @0x14049a264),
     written at task construction @0x1404bd7d2-d9 from the
     submitter's stack arg ([rbp+0x1f0] of 0x1404bd460, ultimately
     `lea 0x10(%r13)` world+0x10 at the sole caller chain
     0x1405ebd20 @0x1405ebee3 -> 0x1404bd460). Body: octree root at
     host+0x140 (`lea 0x140(%r8),%r9 @0x140311ce4` + `lea
     0x140(%r15),%rcx @0x140311cf3` -> recursive overlap
     0x1408e7790 @0x140311cfa): node AABBs are doubles at
     +0/+8/+0x10/+0x18/+0x20/+0x28, children are 8 ptrs @+0x38..
     +0x70, leaf ring header @+0x78 {buckets+0x78 cap+0x80
     off+0x84 size+0x88} holding 8B ptrs; matched walk reads
     [r9+rdx*8] @0x140311d38 then [elem+0x38] @0x140311d3c/43;
     miss path allocs 0x28 node + insert via 0x1408cbdc0
     @0x140311e78 (which tail-calls recursive inserter 0x1408ea500,
     node size 0x98 @0x1408ea62f) + ptr-push into host+0x128 ring
     @0x140311ec4. It NEVER reads 48B damage fields ([+0xc]/[+0x10]
     floats, stride-48) - the +0x140 disp32 overlap in s27/s28 was
     coincidence across two unrelated host types. Sibling scanner
     `0x140311f10` (B lane) confirms: second pass over the same
     spatial host ([ctx+0x140] via lea @0x140312154 ->
     0x1408e7790 @0x140312188), distance-to-point tests @0x1403121c4+.
     Also verified: `0x140310b89` (lea host+0x140 in an unrelated
     fn) calls octree-clear 0x1408ea440 (recursive child free +
     leaf-ring free @0x1408ea497-b8) - spatial lane, not damage.

  4. **HOST+0x12200 STILL HAS NO DRAIN (bounded negative, sharpened).**
     Full-text scan this session: the ONLY stride-48 site feeding
     0x14022eb20 is @0x1405eebaf (the host+0x140 drain above); the
     second 22eb20 caller @0x140563865 builds its record from a
     stack temp (damage = rand-shape @0x1405637b4-c5, byte=0
     @0x14056383c, world floats from int triple @0x14056375b-6d),
     NOT from any ring. No function reads host+0x12200 fields
     (disp32 census s28 stands; `0x12200` text hits = 3, all
     previously classified). The tag-99 producer in 855e20
     (0x14085ca9c append) therefore still has no static consumer:
     either it is drained via a vtable/indirect path with the
     container passed by pointer (not disp32-addressable), or it
     is dead accumulation. Do NOT re-run the disp32 census; needs
     Ghidra field-xref from game-state rcx or a Wine watchpoint on
     [game+0x12210] size writes during a tag-99 event. Note the
     +0x12200 ring shares the EXACT 48B layout and grow helper
     (0x1408e5280, 71 callers image-wide) with host+0x140, so a
     generic drain template now exists (finding 1): search for a
     stride-48 walk whose header is loaded from a passed-in
     container pointer near a 22eb20/22ec40 call - none found in
     the 974-site stride-48 census (only 5eebaf feeds 22eb20).

  5. **Perf/bug notes (no patch):** (a) The host+0x140 drain fans
     out EVERY record to EVERY peer (inner loop over the full peer
     ring per record, no distance culling visible in the block):
     O(records x peers) tag34 allocs per tick. With Lua addDamage
     spam this is quadratic in peer count - flag for A/G (netcode)
     if profiling shows it; E makes no change recommendation
     without counts. (b) If gate byte 0x140cef64f is clear the
     ring is neither drained nor freed (je @0x1405eeb80 ->
     0x1405ef155 skips both the loop and the free @0x1405eec57):
     in that mode producers (7330e0/790850) grow the ring without
     bound. Whether that mode is reachable in normal play is a
     runtime question (setter sites include @0x140846575). (c)
     0x1404a36e0's body+0x238 enqueue has no bounds check on the
     ring index beyond the dispatcher's [payload+0x18] check
     @0x140863ba5 - the edx index itself is unchecked here; B to
     confirm the downstream consumer validates.

- Proposed fixes: none applied (read-only). No new patch proposed.
  Standing proposals unchanged: s13 sea-floor copy, s17-20 dims
  clamp, s24/s25 list0 alloc count 4 (template-evidence-backed, still
  needs B/J eyeball + relocation audit). S28 finding 6's "drain in
  the owning tick" is now concrete for host+0x140 (finding 1) - no
  byte patch drafted; the gate-skip growth in 5(b) is the only
  candidate, pending a human runtime trace.

- Exact next steps for the following session:
  1. Host+0x12200 drain (continued, Ghidra-worker task): xref the
     FIELD from a Ghidra database (game-state rcx +0x12200) or a
     Wine/watchpoint trace on [game+0x12210] writes. Candidates
     already excluded: disp32 census (s28), stride-48+22eb20 scan
     (s29 finding 4 - only 5eebaf), 8b38d0 ptr-clear (s28), spatial
     walker 311c90/311f10 (s29 finding 3, different host).
     Template to match: s29 finding 1's drain block shape.
  2. body+0x238 consumer (B lane, E only if voxel-damage surfaces):
     who reads the 0x28 records enqueued by 0x1404a36e0 and applies
     radius/damage? Sites: ring header at body+0x238, stride (slot*
     5)<<3. E findings: TYPES-E e_body_local_damage_rec_238.
  3. Still open: 49bb80 containers (B lane); 4a50f0 remaining call
     sites; bin format (G) and definition+0x58 (B); sea-floor fix
     (s13) coordination with G; dims clamp (s17-20) and list0 alloc
     (s24/25) still pending human review. Restore PROGRESS-E sessions
     1-12 if transcripts surface; keep appending (do not overwrite).

## 2026-12-09 15:15 UTC (session 30)

- What I looked at this session: FOCUS.md, ../GOAL.md, PROGRESS-E sessions
  13-29 (full arc re-read), SYMBOLS-E/TYPES-E tails, CONFLICTS.md (E-lane
  conflicts unchanged). Took session-29 next steps 1+2: (1) host+0x12200
  drain (static methods only - no Ghidra/REA per FOCUS); (2) body+0x238
  consumer hunt (+ cef64f gate-writer census as supporting work). No
  Ghidra/REA; objdump + python/pefile (.pdata bounds, raw E8/E9 census,
  qword-ref census, disp32 census, JT parse IB-relative, RTTI COL/TD
  parse) only. New scratch in /root/stormworks-re/worker-E/:
  e30_scan.py/e30_scan_out.txt, e30_scan2.py (+out), e30_scan3.py (+out),
  e30_scan4.py (JT convention repro), e30_scan5.py (+out),
  e30_scan6.py (COL validation + 85f6a0 tag99 + cef64f reg-stores),
  e30_86a4c0_ctx/head.txt, e30_1404a3890/1404a3590/14023ff80/
  140846300/14084c850.txt, e30_tag99ser/ser2.txt, e30_gateclear/
  gateA.txt, e30_868620.txt, e30_89d3a0.txt, e30_case99sym.txt,
  e30_77e4f0.txt. Binary SHA-256 re-verified
  d854d69835917fc538e1a47216679729d26550ac96f94fead69109d8480c86e0.
  SYMBOLS-E/TYPES-E session-30 blocks appended (last line wins);
  REJECTED.txt 0x140790f26 line stays fixed (s29 re-homed to 0x140790850).

- Concrete findings:

  1. **HOST+0x12200 STATIC DRAIN: NOT FOUND (bounded negative CLOSED
     statically; this is now the third independent census).** (a) Stride-48
     census over e28_fulltext.txt: 257 `lea (,2)+shl $4` sites in 161 fns;
     ZERO of those fns E8-call any of {0x14022eb20 tag34-builder,
     0x14022ec40 tag35-builder, 0x1404a36e0 local-enq, 0x1404a1bf0
     applier35, 0x1404a5410 register-damaged, 0x1404a2de0 apply-ext}
     (callmap verified this session; sole 48B-appender caller remains
     855e20 @0x14085ca9c). (b) 86a4c0 callees after the 855e20 loop are
     ptr-clears of OTHER rings: 0x14089d3a0 @0x14086ab82 clears ce308
     (divl 0x8 @0x14089d3c7, mov (%rax,%rdx,8) @0x14089d3cd, free-elem
     + buckets, zero cap@+8/size@+0x10 @0x14089d45b/5f); 0x140868620
     @0x14086ab9a walks ce320 (divl ce328 @0x140868668), clears via
     0x1408d3fa0; 0x14086abf4 clears ce338 via 0x1408d3fa0. None take
     +0x12200. (c) 855e20/86a4c0/85f6a0 have ZERO .rdata qword refs and
     ZERO E9 tail-callers - no vtable dispatch reaches them (direct E8
     only: 855e20 sole caller 86a4c0 @0x14086ab6a; 86a4c0 sole caller
     accumulator @0x14084d0ee). (d) disp32 census (s28) stands:
     +0x12200 seen once (@0x14085ca94), +0x12208/0x1220c zero hits.
     Conclusion: the +0x12200 ring is appended (855e20 tag-99 case) but
     has NO static reader anywhere in .text. Either it is drained via a
     generic helper fed a pre-computed container pointer (no disp32
     site - would still need a stride-48 walk somewhere, none found in
     (a)), or the records are applied without ever reading the ring
     (see finding 2: the matching server path re-reads the serialized
     payload, not the ring), or the drain is runtime-only. Do NOT
     re-run any census for this queue. Remaining route is dynamic
     (Wine watchpoint on [game+0x12210]) or Ghidra field-xref - both
     Ghidra/dynamic-worker tasks, not E-static.

  2. **TAG-99 IDENTIFIED + SERVER PATH FOUND (855e20 append is
     client-side staging; server applies from payload, not the ring).**
     Tag 0x63 writers (object alloc + `movq $0x63,0x8(%rax)`):
     @0x14022a44d (factory 0x140228c00, alloc 0x30, vt 0x140ae9988 =
     c_server_to_client_event_respawn_character - DIFFERENT class,
     factory-local tag namespace), @0x1402368b0 (0x140234dd0, alloc
     0x48, vt 0x140b4a0e8), @0x1402c032d/39c (0x1402bfa00, alloc 0x48,
     vt same). vt 0x140b4a0e8 COL* 0x140bc5c48 sig=1 TD 0x140cd6a80
     ".?AUc_client_to_server_request_damage_raycast@@" (COL parse
     validated this session against vt 0x140baf030 -> "..._contact@@"
     and vt 0x140b83960 -> "..._add_vehicle_damage@@" - NOTE s29's
     vt 0x140baf030 name "damage_radius" is WRONG per RTTI:
     c_server_to_client_event_add_vehicle_physics_contact; handoff
     for G/A to reconcile, E does not rename another lane's class).
     Serialize slot0 0x1402347a0 (.pdata absent): wire groups
     +0x10 qword (@0x1402347b1-b5), +0x28 qword, +0x40 dword
     (@0x140234836-50). Server dispatcher 0x14085f6a0 JT 0x1408682bc
     (IB-relative decode verified) idx98/tag99 -> 0x1408639b7:
     movups [rax+0x18] + movsd [rax+0x28] to stack [rbp+0x930/940],
     rcx=[r13+0xce190]+0x38, rdx=rbx, r8=r15, r9=movzwl [r12+0x10],
     [rsp+0x20]=&tmp [rsp+0x28]=game+0xce600, call 0x14077e4f0
     @0x1408639fe; then [r15+0x338]==[r12+0x10] check else drop
     @0x140863a0b-11. 0x14077e4f0 (sole E8 caller; walks host+0x1d8
     ptr ring matching [elem+0x80]==r9w @0x14077e547/558, chains
     [elem+0x98] @0x14077e566, enqueues via 0x140236ed0 @0x14077e691/
     753 carrying world floats [rbp+0x3f4/404/408] -> [+0x18/20/24]
     @0x14077e73a-47, calls 0x1407818f0/0x140781df0/0x1404e0660/
     0x1404e07c0) NEVER reads game+0x12200. So tag-99 damage is
     applied server-side from the wire payload; the 855e20 +0x12200
     append is a client-side mirror/staging copy with no static
     consumer (consistent with finding 1). Whether the ring is dead
     accumulation (leak-shaped: grow-doubling, no shrink) or drained
     through an unindexed generic path is a runtime question - flagged
     below, no patch drafted.

  3. **BODY+0x238 CONSUMER: NOT FOUND; top suspect 0x1404a3890
     EXCLUDED (it is definition mesh-graph code, stack-local ring).**
     Stride-40 census (`lea (,4)+shl $3`): only 13 sites / 12 fns;
     intersection with +0x238(%reg) fns (200 fns) = {0x1403e6d00}
     alone (B lane: sole caller @0x1403e5664; not decoded here).
     Disp32 raw hits: 0x238=658, 0x240=1061, 0x244=100, 0x248=732 -
     header-neighbour filtering at this density is inconclusive
     statically (most are unrelated structs' +0x238 fields, e.g.
     `[session+0x238]` vcall @0x14008ce80). The stride-48 heavyweight
     0x1404a3890 (4572B, pdata 0x1404a3890-0x1404a4a6c, sole caller
     @0x1404becd7 in 0x1404be600-0x1404bf058 with rdx=rdi+0x68,
     r14=rdi+0x140, r15=rdi+0xe0) walks host+0x408 ptr ring, gates
     [elem+0x38]==3 && [elem+0x3c]==0 @0x1404a3974-82, transforms via
     body matrix, resolves linked children via slots +0x390/398
     (mode1) / +0x380/388 (mode2), and appends into a STACK-LOCAL
     48B container at [rsp+0x28] (grow 0x1408e5280 @0x1404a3c00/de0,
     stride-48 @0x1404a3c2a/e0a): mode1 rec [+0]=rbx [+0x10]=rdi
     [+0x18/1c/24]=world ints [+0x2c]=node id; mode2 rec [+8]=rsi.
     Tail removes/shrinks the local ring, then builds 0x2f/0x7e allocs
     (1.0f floats @+4/+8, 20.0f f64->f32 0x41a00000 @+0x44) appended
     via 0x1408e2260 and finalized via 0x1402f0af0. This is vehicle-
     DEFINITION mesh/graph assembly (definition+components lane),
     not the 0x28-stride body-damage drain. Its neighbour
     0x1404a3590 (324B, callers @0x14049bfc5/@0x14049c404) + 0x1404a36e0
     producer form the damage-enqueue family; the +0x238 reader
     remains unfound - likely a vtable/indirect or unindexed walk.
     Hand to B with the stride-40 shortlist {0x1403e6d00} + 13-site
     census in e30_scan_out.txt. E claims no consumer.

  4. **CEF64F GATE FULLY MAPPED (s29 finding 5(b) RESOLVED: no-drain
     mode is threaded/menu mode BY DESIGN, not a leak).** Byte
     0x140cef64f = fixed-step-mode flag (G override name
     g_fixed_step_mode_flag, SYMBOLS-G; K/A concur). Writers:
     imm =1 @0x140846575 (game_session_host_start 0x140846300, then
     cef64e=online_flag @0x14084657c, disconnect_cleanup + begin_as_
     host @0x14084658a/5da; 6 E8 callers menu host cases) and
     @0x14084cb40 (c_application_state_game::virtual_24 0x14084c850,
     vtable slot3 qword 0x140b104b8, ONLY if [this+0xce390]!=0,
     cef64e=0 paired); imm =0 @0x1402401a1 (network_session_teardown
     0x14023ff80 tail, cef64e=0 first @0x14024019a); register-stores:
     mov %bl @0x14083a843 (=0, menu init), mov %dil @0x14083f225/
     @0x14084428d/@0x14084434a (paired cef64e=1 - threaded/online
     menu states), mov %dil @0x14088f9df (tile editor, cef64e=0).
     The other 29 movzbl sites are READERS. In 86cfa0
     (network_session_tick, pdata 0x14086cfa0-0x14086d660) there is
     NO cef64f reference at all - G's "cleared once per tick" note
     does not hold for this fn (the clear-pair @0x14083f225 lives in
     menu fn 0x14083e420); correction noted for G. Consequence for
     s29 drain: when cef64f==0 (menu / threaded online tick), the
     host+0x140 ring is neither drained nor freed BY DESIGN (the
     threaded path processes damage inline - cf. SYMBOLS-E line for
     0x1405797b0: cef64f!=0 skips mutex-queue drain and selects
     direct holder processing @0x140573e60). S29's unbounded-growth
     worry is therefore REFUTED for normal play: growth only occurs
     if producers run while in menu mode, which the state machine
     does not do (producers are Lua/type45 in-game only). No fix
     proposed.

  5. **86a4c0 ORDER (supporting, fixes s28 call-graph sketch):**
     game_state_fixed_step 0x14086a4c0 (10970B, sole caller
     @0x14084d0ee accumulator budget 1000/r15d) runs, in order:
     packet-handler 0x14023f1c0 x2 (@0x14086a5b7, G
     network_host_dispatch_incoming_packet; second call is the
     [packet+0x98] chain walk @0x14086a5a5-d8 with 0x140189280
     iterator - NOT a second dispatch), logic-event dispatch
     0x140790850 loop (@0x14086aad7), 0x14085e920 (@0x14086ab1d),
     0x140851de0 (@0x14086ab2b), 855e20 loop over ce308
     (@0x14086ab40-79, r9=[ring+rdx*8] @0x14086ab5d), ce308 clear via
     0x14089d3a0 (@0x14086ab82), 0x140868620 (@0x14086ab9a), tag-0x0e
     filter + 0x140784e30 (@0x14086abe8), ce338 clear via 0x1408d3fa0
     (@0x14086abf4). 23f1c0's own type-switch (0=create,1=queue,
     2=deserialize,3=set +0x138) is A/G lane. The +0x12200 append
     therefore happens AFTER logic-event dispatch within the same
     fixed step, but nothing later in the step reads it (finding 1).

  6. **Perf note (no patch):** host+0x140 tag34 fan-out remains
     O(records x peers) per fixed tick (s29 5(a), unchanged). The
     +0x12200 ring (finding 2) grows on every tag-99 event with no
     static shrink - IF a runtime trace shows [game+0x12210] monotonic
     over a multiplayer session, that is a genuine unbounded-growth
     leak worth a drain/free in the 86a4c0 tail (after the 855e20
     loop, beside the ce308 clear); do NOT draft bytes until the
     trace exists, and do NOT wire ptr-clears 8b38d0/89d3a0 to it
     (stride corruption, s28 finding 4).

- Proposed fixes: none applied (read-only). No new patch proposed.
  Standing proposals unchanged: s13 sea-floor copy, s17-20 dims
  clamp, s24/s25 list0 alloc count 4 (template-evidence-backed, still
  needs B/J eyeball + relocation audit). S29 5(b) gate-skip growth
  candidate is WITHDRAWN per finding 4. New candidate (NOT drafted):
  +0x12200 drain in 86a4c0 tail, pending runtime trace (finding 6).

- Exact next steps for the following session:
  1. DYNAMIC (needs Wine/Ghidra worker): watchpoint on
     [game-state+0x12210] size writes during a tag-99 (damage-raycast)
     event - confirm whether the ring is ever read/shrunk. Static
     censuses exhausted (s28 disp32, s30 stride-48 + vtable + callee).
     Ghidra alternative: field-xref on game+0x12200 from 86a4c0's rcx.
  2. B lane: body+0x238 consumer. Shortlist this session: stride-40
     fn 0x1403e6d00 (sole caller @0x1403e5664) is the ONLY stride-40
     fn touching +0x238; 0x1404a3890 excluded (definition mesh-graph).
     If 0x1403e6d00 is not it, the consumer is vtable/indirect - needs
     Ghidra xref on body+0x238 field from tag34 dispatcher context
     (body ptr = 0x1408bac00 result at 0x140863bc1).
  3. G/A handoff: RTTI name for vt 0x140baf030 is
     c_server_to_client_event_add_vehicle_physics_contact (TD-verified
     s30), NOT "damage_radius" (s29 E name - E retracts its SYMBOLS-E
     c_server_to_client_event_damage_radius line by this note; last-
     line-wins correction to be appended NEXT session if G confirms).
     Also: G's "cef64f cleared in 86cfa0 once per tick" does not hold
     (no cef64f ref in 0x14086cfa0-0x14086d660, verified s30).
  4. Still open: 49bb80 containers (B lane); 4a50f0 remaining call
     sites; bin format (G) and definition+0x58 (B); sea-floor fix
     (s13) coordination with G; dims clamp (s17-20) and list0 alloc
     (s24/25) still pending human review. Restore PROGRESS-E sessions
     1-12 if transcripts surface; keep appending (do not overwrite).

## 2026-12-09 15:15 UTC (session 31)

- What I looked at this session: FOCUS.md, ../GOAL.md, PROGRESS-E sessions
  13-30 (full arc re-read), SYMBOLS-E/TYPES-E tails, CONFLICTS.md (E-lane
  conflicts unchanged). Took session-30 next step 2: the body+0x238 consumer
  shortlist item `0x1403e6d00` (sole stride-40 fn touching +0x238 per s30).
  No Ghidra/REA per FOCUS; objdump + python/pefile (.pdata bounds, E8/qword
  census, RTTI COL/TD parse, disp-window scan over e28_fulltext.txt) only.
  New scratch in /root/stormworks-re/worker-E/: e31_3e6d00.txt (full fn),
  e31_3e5510_caller.txt (slot89 body + call site), e31_4a36e0.txt (producer
  re-dump), e31_3e6d00_raw.txt. Binary SHA-256 re-verified
  d854d69835917fc538e1a47216679729d26550ac96f94fead69109d8480c86e0.
  SYMBOLS-E/TYPES-E session-31 blocks appended (last line wins).

- Concrete findings:

  1. **s30 SUSPECT `0x1403e6d00` EXCLUDED - it is the winch slot89
     cable-mesh builder, NOT the body+0x238 consumer.** Full decode
     (3084B, pdata 0x1403e6d00-0x1403e790c; sole E8 caller @0x1403e5664 in
     `0x1403e5510`; ZERO qword refs - no vtable slot of its own).
     `0x1403e5510` is winch vtable slot89 (+0x2c8): verified this session
     by COL parse - vt 0x140ba1920 at vt-8=`0x140bcaf68`, sig=1/off=0/cd=0,
     TD 0x140cd05e8 ".?AUc_scene_vehicle_component_winch@@";
     `[vt+0x2c8]=0x1403e5510`, `[vt+0x2d0]=0x1403e56d0` (19B slot90 shim ->
     0x1408f75c0 with rcx=arg2, rdx=rcx+0x530 holder), `[vt+0x210]=0x14033a2d0`
     (base slot66). The slot89 body 0x1403e5510 (436B) builds two 28B-vert
     buffers (0x1680 + 0x1b0 allocs via 0x1409b6adc, index pattern
     `[0,1,2,2,3,0]`-family @0x1403e55b0-604, colour tag 0xff202020 @+0xc
     @0x1403e5620) then calls 0x1403e6d00(rcx=component, rdx=arg2)
     @0x1403e5664. Inside 3e6d00: gate `[rcx+0x498]!=0` @0x1403e6d61
     (je exit @0x1403e78b9); fresh 0x1680 buffer via 0x1409b6adc
     @0x1403e6d9a (rsi); tag pre-fill 0xff000000 @vert+0xc stride 0x28
     loop @0x1403e6dd0-e3; up to 9 source records @rbp/r14+=0x48
     (`cmp $9,%r15d` @0x1403e7805) read as double triples
     ([[rcx+0x498]+8] array @0x1403e6e10-17, movups/movsd @0x1403e6e1b-1f);
     orthonormal-frame construction (normalize with fallback
     (1.0,0,0) from global 0x140bb434c=1.0f @0x1403e6e01, 0.9f gate vs
     0x140bb42b4=0.9f @0x1403e6f32-3a, cross products @0x1403e700b-50);
     length scale `movss [def+0x398]` via `[rcx+0x58]` @0x1403e7057-5b;
     4 verts/point emitted at 28B stride (`r15<<4` + `(x*5)<<3`
     @0x1403e7093-99, stores `(rsi,rax,8)+0x0..0x270`); colours/normals
     interleaved; delta-vs-`[rcx+0x540]` block @0x1403e75e4+ gated by
     frame byte `[rcx+0x550]` (@0x1403e75e7 cmpb, set 1 @0x1403e7638);
     tail holder swap: if `[rcx+0x530]` differs, alloc 0x28 holder
     (vt 0x140b6abe8, +0x90/+0x28 sizes @0x1403e7866/6d) + insert via
     0x1408f4750(arg2) @0x1403e7895, free old buffer 0x1409b6ac0
     @0x1403e78ab. The "+0x238/+0x240/+0x244/+0x248" stores that put
     3e6d00 on the s30 shortlist (@0x1403e751b/59c/5a5/ae) are FLOAT
     OFFSETS into this fresh 0x1680 vertex buffer (`(%rsi,%rax,8)`),
     not the body+0x238 ring header - the stride-40 census hit was a
     coincidental disp32 overlap (same trap class as s29 finding 3).
     Named `vehicle_component_winch_build_cable_mesh` in SYMBOLS-E
     (B/render lane owns per-body slot89 decode; E records the
     exclusion only).

  2. **BODY+0x238 CONSUMER: STILL NOT FOUND (bounded negative extended).**
     Re-derived the stride-40 census this session (13 sites / 12 fns over
     e28_fulltext.txt): `0x1403e5510` + `0x1403e6d00` (finding 1, winch
     mesh); `0x1403e6d00`'s grow-internal neighbours `0x1408e12a5/1302/1342`
     are fragments of the generic grow helper itself (finding 3);
     remaining sites are bare allocation-size computations, not ring
     walks: helper `0x14050b46e` @0x14050b497-9a (`lea (%rdx,%rdx,4)` +
     `shl $3` then `lea 0x28(%r8)` size math), `0x1407632d0`
     @0x1407659b6-b9 (identical idiom), allocator-caller
     `0x1407f1400` @0x1407f157d-88 (size -> 0x1409b6adc arg), and the
     capacity-fill loops `0x14051cb00` @0x14051cc24-30 (`cmp $0x3c00`
     bound) / `0x140531ec0` @0x140532414-26 (`cmp $0x1f40` bound) - both
     compare a byte-size against a fixed cap immediately after the
     stride-40 lea, i.e. "allocate N*40 bytes" fills, not slot-indexed
     ring reads (their slot probes use `(slot<<5)` 32B stride on a
     +0x28 base with `movzwl` keys, @0x14051cc60-6e / @0x140532437-47,
     a different container family). Grow-site intersection: of the 69
     E8 call sites of grow helper `0x1408e1290` image-wide, exactly ONE
     has a `0x238(` header access in the preceding 40 instructions -
     the producer itself @0x1404a3720. No other function grows OR walks
     a stride-40 ring at a +0x238 header. Do NOT re-run the stride-40 or
     disp32 censuses; the consumer, if it exists statically, must walk
     without a cap-divide/grow (bucket-linear by size only) or be
     vtable/indirect - needs the Ghidra field-xref on body+0x238 from
     the tag34 dispatcher context (body ptr = 0x1408bac00 result at
     0x140863bc1, s29 finding 2) or a dynamic watchpoint. Handed to B
     with this evidence trail; E claims no consumer.

  3. **Grow helper `0x1408e1290` named: `hash_ring40_grow` (generic).**
     Full head decoded this session (pdata entry 0x1408e1290; the
     `0x1408e12a5/1302/1342` "fns" in census listings are interior labels
     of this one function, not separate entries): if `[hdr+0x10]` size
     == newcap (edx) return; newcap==0 -> free buckets, store null+cap0;
     else alloc newcap*40 via 0x1409b6adc @0x1408e12bf, memcpy-wrap old
     buckets preserving order from `[hdr+0xc]` offset (0x1409a1120 calls
     @0x1408e131c/1336), free old, store new buckets+cap. Generic 40B-ring
     grow, sibling of 8e5280 (48B) / 8e2260 (ptr); 69 E8 callers, NOT
     specific to body+0x238. Producer re-verified by fresh dump
     (e31_4a36e0.txt): `lea 0x238(%rcx),%rbx` @0x1404a36ef; grow when
     size==cap -> newcap=min(2*cap,0x20) @0x1404a370f-20; slot =
     (off-1+newsize)%cap via `div %r8d` @0x1404a3745 (cap reloaded
     @0x1404a3728); stride `(slot*5)<<3` @0x1404a374a; stores match
     TYPES-E e_body_local_damage_rec_238 exactly ([+0x1c]=radius xmm2
     @0x1404a3765, [+0x20]=damage stack f32 @0x1404a3731/37a8,
     [+0x24]=flag al @0x1404a377a with al zeroed @0x1404a3748 - flag
     byte is always 0 in the producer as dumped; the payload+0x38==1
     serialize test is the REMOTE side, s29).

- Proposed fixes: none applied (read-only). No new patch proposed.
  Standing proposals unchanged: s13 sea-floor copy, s17-20 dims clamp,
  s24/s25 list0 alloc count 4 (template-evidence-backed, still needs
  B/J eyeball + relocation audit). The +0x12200 candidate drain in the
  86a4c0 tail (s30 finding 6) remains pending a runtime trace; do not
  draft bytes.

- Exact next steps for the following session:
  1. DYNAMIC/Ghidra-worker tasks only (static censuses exhausted for both
     queues): (a) Wine watchpoint on [game+0x12210] size writes during a
     tag-99 event; (b) Ghidra field-xref on body+0x238 from the tag34
     dispatcher context (0x1408bac00 body ptr @0x140863bc1) for the
     stride-40 consumer - candidates already excluded: stride-40 census
     (s31 finding 2), 3e6d00 winch mesh builder (s31 finding 1), 4a3890
     definition mesh-graph (s30). If neither is available to a light
     worker, PARK both queues and do not re-census.
  2. G/A handoff outstanding (s30 step 3): RTTI name for vt 0x140baf030
     (c_server_to_client_event_add_vehicle_physics_contact, TD-verified
     s30) vs E's retracted "damage_radius" SYMBOLS-E line - correction
     appended s30 (0x1402222b0 line), still needs G confirmation; and
     G's "cef64f cleared in 86cfa0" does not hold (s30). No E action
     until G responds.
  3. Still open: 49bb80 containers (B lane); 4a50f0 remaining call sites
     (vehicle_body_register_clean_voxels_for_matched_bodies 0x1404a50f0,
     6 E8 callers known - context decode of B/G-lane callers only if an
     E-lane voxel body surfaces); bin format (G) and definition+0x58
     (B); sea-floor fix (s13) coordination with G; dims clamp (s17-20)
     and list0 alloc (s24/25) still pending human review. Restore
     PROGRESS-E sessions 1-12 if transcripts surface; keep appending
     (do not overwrite).

## 2026-12-09 15:22 UTC (session 32)

- What I looked at this session: FOCUS.md, ../GOAL.md, PROGRESS-E sessions
  13-31 (full arc re-read), SYMBOLS-E/TYPES-E tails, CONFLICTS.md (E-lane
  conflicts unchanged). Took session-31 next step 3: context of the 6
  E8 callers of `vehicle_body_register_clean_voxels_for_matched_bodies
  0x1404a50f0` (open since s11/s13 as "B/G lane contexts unexamined").
  No Ghidra/REA per FOCUS; objdump + python/pefile only. New scratch in
  /root/stormworks-re/worker-E/: e32_c1_7da424.txt, e32_c2_7f81b4.txt,
  e32_c3_7f977c.txt, e32_c4_7f9ce0.txt, e32_c5_7fb80f.txt,
  e32_c6_80bbe9.txt (caller windows), e32_4a50f0_51d0.txt (matcher +
  worker re-dump), e32_4a4d50.txt (producer + enumerator),
  e32_813d90.txt, e32_meshinst.txt. Binary SHA-256 re-verified
  d854d69835917fc538e1a47216679729d26550ac96f94fead69109d8480c86e0.
  SYMBOLS-E/TYPES-E session-32 blocks appended (last line wins).

- Concrete findings:

  1. **All 6 callers decoded; signature corrected to 5 args.** Fresh
     matcher dump (e32_4a50f0_51d0.txt): rcx saved to r13 (forwarded as
     rdx to 51d0 @0x1404a5188), rdx->r14 (24B records container),
     r8->r15 (8B ptr container), r9b->r12 (flag, movzbl @0x1404a5100,
     forwarded as r9b @0x1404a5184). The s13 SYMBOLS-E line's
     `(arg2_ctx, records24_container, body_ptr_container, uint8_t flag)`
     omits the split of rcx; corrected line appended s32. Every call
     site passes: rcx=[editor+0x8] (body/ctx), rdx=lea of a 24B
     container (stack-local or [rbp-0x20]/[rbp+0xa8]/[rbp+0x38]),
     r8=[editor+0x13c8]qword (c2-c6 direct) or result of
     `0x14017b3b0(rsi+0x13c8)` (c1 @0x1407da409-410), r9b=byte at
     [[editor+0xe38]] (movzbl via `mov 0xe38(%rsi),%rax; movzbl (%rax)`
     @0x1407f81a0/977c-window/9ccd/fb7fb/80bbd5; c1 via ebx
     @0x1407da406-415). NO other E8 callers exist (e13 census stands;
     re-verified by caller-window greps this session).

  2. **Caller contexts (all editor rebuild tails, not gameplay).**
     - C1 @0x1407da424: gated by `[editor+0xe58]-1<=1` jbe-skip
       @0x1407da3dd-ee (mode 1/2); preceding slot84 *0x2d0 / slot?? calls
       @0x1407da3b7/da3; records filled by `scene_vehicle_register_editor_
       voxels 0x140813d90` @0x1407da3fa (lea [rbp-0x20], rdx=r14 comp).
     - C2 @0x1407f81b4: tail after ring-clear bookkeeping (0x1408e2260
       shrink @0x1407f818d, [rsi+0xb80]=rbx store @0x1407f8192);
       rdx=lea [rsp+0x78].
     - C3 @0x1407f977c: after holder-refcount free chain
       (0x14095c65c x2 @0x1407f9726/33, [rbp+0x68]=0) and optional
       0x14092d5b0 @0x1407f975a; rdx=lea [rbp+0xa8].
     - C4 @0x1407f9ce0: identical free chain (0x14095c65c @0x1407f9caa/b7)
       after 0x14092d6f0 @0x1407f9c5f; rdx=lea [rbp+0x38].
     - C5 @0x1407fb80f: after component walk via slot12 *0x60 x3
       @0x1407fb7bf/7cd/7e0 with [result+0x148] child check
       @0x1407fb7d0; 0x1404a4d50 called on comp @0x1407fb7b4 and on
       [result+0x148] @0x1407fb7ef; rdx=lea [rsp+0x30].
     - C6 @0x14080bbe9: same shape as C5 on rbx editor (0x14080bb8f/c9).
     Common shape: editor state object (rsi, or rbx in C6) whose +0x8
     is the body/ctx, +0x13c8 holds the ptr-container, +0xe38 holds a
     byte* flag cell. These are vehicle-editor rebuild paths
     (0x1407dxxxx-0x14080xxxx), NOT runtime damage paths.

  3. **Producer chain decoded: `0x140813d90` -> `0x1404a4d50` ->
     `0x1404a4ee0`.** 813d90 (sole caller C1): 0x1404a4d50(comp,records)
     @0x140813da6; if slot12 *0x60(comp)!=0 and [result+0x148]!=0 repeats
     on the child [result+0x148] @0x140813ddf. `component_register_
     voxels_by_bounds 0x1404a4d50` (~390B): slot81 *0x288(comp,&tmp)
     -> voxel min int3 (B/J slot81 naming); transformed by comp int
     matrix [comp+0x30..0x50] @0x1404a4d95-dd4; slot82 *0x290(comp) ->
     voxel max; transformed @0x1404a4df6-e45; per-axis union
     {max+1+origin[comp+0x18/1c/20], min-origin} -> stack max@[rsp+0x20],
     min@[rsp+0x30] @0x1404a4e38-b6; tail `call 0x1404a4ee0` (rcx=&min,
     rdx=&max, r8=[comp+0x28] key, r9=records) @0x1404a4eba.
     `component_enumerate_16aligned_cells_into_records 0x1404a4ee0`
     (~510B, sole caller 4a4d50): per-axis floor16 helpers
     (cltd/and $0xf/sar $4 + neg-adjust @0x1404a4ef0-f77) -> cell-lo
     (<<4, stored @[rsp+0x24/0x80]) and cell-hi bound; triple loop
     step +0x10 @0x1404a50b1/5099/5081 inclusive; inner dedup probe
     into 24B records container (div @0x1404a5006, triple cmp
     @0x1404a500d-1e, key cmp [elem+0x10]==r14 @0x1404a5020); miss ->
     grow 0x1408e1930 @0x1404a5046, store {x,y,z,key} @0x1404a5073-7c.
     So the 24B input records of 4a50f0 are 16-voxel-aligned cell
     origins with key = component ptr ([comp+0x28] in 4a4d50).

  4. **Worker tail re-verified (51d0 mesh install).** `vehicle_body_
     register_clean_voxel 0x1404a51d0` (563B, s11): dedup by triple in
     body+0x510 container (size@+0x520), append {min, max=min+16}
     (grow 0x1408e1930 @0x1404a5286), calls clean builder 0x1404a6d70
     @0x1404a5320; if out[sector] count!=0 and first elem [elem+0x10]!=0
     (@0x1404a5325-47) installs via 473800(ensure cell)/473740(clear)/
     4736b0(append)/473410(install) loop @0x1404a5353-a3; else removes
     record 0x1408bd120 @0x1404a53ba + 473910(remove cell) @0x1404a53cc.
     Matches s11/s13 names; no correction needed. Grow helper
     `hash_ring24_grow 0x1408e1930` named s32 (generic 24B-ring grow,
     sibling of 8e2260/8e5280/8e1290).

  5. **Perf note (no patch):** enumerator 4a4ee0 dedups by LINEAR scan
     (O(records) per cell, @0x1404a5000-502d loop with div per probe):
     total O(cells x records) = O(n^2) in the 16-aligned cell count,
     and 4a50f0 adds a second O(records x bodies) linear match
     (@0x1404a5160-5173). On a large editor vehicle (thousands of
     cells) this is editor-hitch-shaped; no change proposed without
     counts (editor-only path, not per-frame).

- Proposed fixes: none applied (read-only). No new patch proposed.
  Standing proposals unchanged: s13 sea-floor copy, s17-20 dims clamp,
  s24/s25 list0 alloc count 4 (template-evidence-backed, still needs
  B/J eyeball + relocation audit). The s13 flag-byte semantics (byte
  at [[editor+0xe38]]) is now proven at all 6 sites; its meaning
  (clean/dirty mode?) belongs to B/editor lane.

- Exact next steps for the following session:
  1. PARKED (do not re-census, needs Ghidra/dynamic worker): host+0x12200
     drain (Wine watchpoint on [game+0x12210] / Ghidra field-xref) and
     body+0x238 consumer (Ghidra field-xref from tag34 dispatcher
     context @0x140863bc1). Both statically exhausted (s28-s31).
  2. G/A handoff outstanding (s30): RTTI correction for vt 0x140baf030
     appended s30 (E name retracted); still needs G confirmation.
     G's "cef64f cleared in 86cfa0" does not hold (s30). No E action.
  3. Still open: 49bb80 containers (B lane); bin format (G) and
     definition+0x58 (B); sea-floor fix (s13) coordination with G;
     dims clamp (s17-20) and list0 alloc (s24/25) still pending human
     review. New E-lane candidates if wanted: flag byte [[editor+0xe38]]
     writers (editor mode semantics, B lane); 4a4ee0 quadratic dedup
     profiling (editor lane). Restore PROGRESS-E sessions 1-12 if
     transcripts surface; keep appending (do not overwrite).

## 2026-12-09 15:20 UTC (session 33)

- What I looked at this session: FOCUS.md, ../GOAL.md, PROGRESS-E sessions
  13-32, SYMBOLS-E/TYPES-E tails, CONFLICTS.md (E rows: 0x140391620/16f0/19b0
  vs G, 0x1402e4360 vs J), REJECTED.txt (5 lines, none E-current).
  Took the long-standing open item "bin format (0x140919a10), G lane"
  (s1-s32 next steps) as E-lane terrain work, plus the s18 item
  "0x1403916f0 middle section" insofar as G/J have since decoded it
  (checked overlap before starting; see finding 3). No Ghidra/REA per
  FOCUS; objdump + python/pefile only. New scratch in worker-E/:
  e33_919a10.txt, e33_918770.txt, e33_918e00.txt, e33_9194d0.txt,
  e33_919e30.txt, e33_564ba0.txt, e33_564500.txt, e33_564260.txt,
  e33_564a10.txt, e33_8f3460.txt, e33_3919b0.txt. Binary SHA-256
  re-verified d854d69835917fc538e1a47216679729d26550ac96f94fead69109d8480c86e0.
  SYMBOLS-E/TYPES-E session-33 blocks appended (last line wins).

- Concrete findings:

  1. **Map-geometry .bin format FULLY DECODED (closes the s1-s32
     "bin format (G)" item).** `0x140919a10` is only a 98B generic
     node-tree exchange wrapper (mode [ctx+0x20]: 0=named read,
     1=stream -> tail `0x140564ba0`); the real readers are reached
     from `map_geometry_data_exchange_fields 0x140564ba0` (657B):
     11 layer fields (stride 0x30) via `0x140919ba0` ->
     `map_geometry_layer_verts_exchange 0x140918770` (1680B) and
     `map_geometry_layer_inds_exchange 0x140918e00` (1744B), then
     10 contour fields (stride 0x18) via `0x140919e30` ->
     `map_geometry_contour_elems_exchange 0x1409194d0` (1352B) with
     per-elem helper `map_geometry_elem_exchange_fields
     0x140564500` ("pos" @0x140b1278c, "uv" @0x140b9287c).
     Stream (mode1) layout, verified against ALL 1812 shipped
     `rom/data/tiles/*_map_geometry.bin` files:
       11 layers x { u16 vert_count, nv*12B {f32 x,y,z},
                     u16 ind_count, ni*2B u16 }
       10 contours x { u16 count, nc*20B {f32 x,y,z,uv_u,uv_v} }
     - Counts are u16 (helper 0x1408f3460 read); reader rejects
       count-1 > 0x7fff (i.e. accepts 0-as-abort or 1..0x8000) at
       918770 @0x140918c0d-18 / 918e00 @0x1409192a2-ad /
       9194d0 @0x1409198c0-cb. Per-elem gates: verts 12B
       (`cmp $0xc` @0x14091893f), inds 2B (`cmp $2` @0x140918fb4),
       contour pos 12B / uv 8B (@0x140564593/625).
     - 1102 files end exactly after contours_9; 710 append a
       trailing u32 0x00000000 (ignored - reader stops). Either is
       accepted. No magic/header. First vert of arctic_tile_22:
       (-500.0, 0.0, 114.2578125); max ind == nv-1 in checked layers.
     - In-memory: layer pair {verts @+0x00 (12B elems), inds @+0x18
       (u16)} stride 0x30; contour elems 20B {pos3, uv2}
       (TYPES-E s33). Layer verts carry pos only in the stream;
       contours carry pos+uv through 564500. NOTE: 918770 copies
       12B pos directly and does NOT call 564500 (only 9194d0 does).
     - Named mode (mode0) is the same data as a node tree:
       field "verts"/child "v" (0x140b92858/0x140b0f9a8) and
       "inds"/child "i" (0x140b92880/0x140b0f790) - the .bin is the
       stream serialization of that tree via 0x1401f7050 in
       `0x140564a10` (call @0x140564b11 -> 919a10).

  2. **No bounds bug in the bin readers (negative, with evidence).**
     Every count is range-checked (1..0x8000) before allocation;
     per-elem remaining-bytes gates (12/2/8B) abort silently to the
     fn exit if the stream is short. The u16 count caps a layer at
     32768 verts / 32768 inds - consistent with shipped maxima
     (largest checked layer ~2178 inds). A crafted .bin cannot
     overrun via counts; worst case is a truncated load (empty
     layer) - no crash shape found. No patch proposed.

  3. **3919b0 conflict SETTLED by full dump (supporting).**
     `microprocessor_grid_child_factory 0x1403919b0` (347B,
     e33_3919b0.txt): decrement chain @0x1403919b9-dc maps r8d
     0->0xb8, 1->0xb8, 5->0x1b8, 6->0x4e8, 7->0x108 (ctors as in
     SYMBOLS-E s21), 2/3/4->null. This matches E's s21 line and
     J's set {0,1,5,6,7}; G's SYMBOLS-G line ("1->0xb8, 6->0x1b8,
     7->0x4e8, 8->0x108") is off by one (counted post-decrement).
     J's added "tail removes via 0x1408c65d0 / links via
     0x14038f340" describes the CALLER 0x1403916f0, not this leaf
     (zero ring ops in the dump). Correction appended to
     SYMBOLS-E (last line wins); a human/G/J should reconcile
     CONFLICTS.md rows 156-158. The 3916f0 middle section itself
     was already decoded by G (d_sess50_391780) and J
     (SYMBOLS-J:243-244) - E does not re-decode it. Remaining
     sub+0x110/+0x128 scan detail is G-lane; E-lane interest was
     only the factory leaf, now closed.

- Proposed fixes: none applied (read-only). No new patch proposed.
  Standing proposals unchanged: s13 sea-floor copy, s17-20 dims
  clamp, s24/s25 list0 alloc count 4 (template-evidence-backed, still
  needs B/J eyeball + relocation audit). The bin readers need no
  fix (finding 2).

- Exact next steps for the following session:
  1. Ghidra/dynamic-worker tasks only (static censuses exhausted,
     s28-s32): host+0x12200 drain watchpoint / field-xref;
     body+0x238 consumer field-xref from tag34 dispatcher context
     @0x140863bc1. PARK both for light worker.
  2. G/A handoff outstanding: vt 0x140baf030 RTTI correction (s30,
     appended), G's cef64f note (s30), and now the 3919b0 flag
     off-by-one (finding 3). E takes no further action until G
     responds.
  3. Still open: 49bb80 containers (B lane); definition+0x58 (B);
     sea-floor fix (s13) coordination with G; dims clamp (s17-20)
     and list0 alloc (s24/25) still pending human review; editor
     flag byte [[editor+0xe38]] writers (B lane, s32).
     Restore PROGRESS-E sessions 1-12 if transcripts surface;
     keep appending (do not overwrite).

## 2026-12-09 15:21 UTC (session 34)

- What I looked at this session: FOCUS.md, ../GOAL.md, PROGRESS-E sessions
  13-33, SYMBOLS-E/TYPES-E tails, CONFLICTS.md (E rows unchanged),
  REJECTED.txt (1 E line: 0x140790f26 inside 0x140790850 - already
  corrected s29, no action). Took two small E-lane leftovers: (a)
  entry+0x178 triple ring readers (open since s10 "readers unfound");
  (b) B-named heightfield get/add (0x140312a90/0x140312ca0) bounds/wrap
  verification (E-lane terrain, B owns names). No Ghidra/REA per FOCUS;
  objdump + python/pefile (E8 census, .pdata bounds, mod=10 disp32
  census with capstone assist) only. New scratch in worker-E/:
  e34_hf_full.txt, e34_hfscan.py/.txt(out), e34_disp178.py/_out.txt,
  e34_disp178b.py/_out.txt, e34_589390.txt. Binary SHA-256 re-verified
  d854d69835917fc538e1a47216679729d26550ac96f94fead69109d8480c86e0.
  SYMBOLS-E/TYPES-E session-34 blocks appended (last line wins).

- Concrete findings:

  1. **entry+0x178 triple ring: NO STATIC READER; key = island
     template id.** Writer re-verified (e34_589390.txt):
     `tile_entry_register_grid_triple_178 0x140589390`: entry via
     host+0x40 array + row adjust (grid_x*1000 > 156000.0f @0x140bb4de0,
     `divl [host+0x48]` @0x1405893dd, stride 0x270 @0x1405893e2);
     linear dedup over entry+0x178 ring (size@[+0x188] @0x1405893ed,
     cap@[+0x180], off@[+0x184], stride `(idx*3)<<2` @0x140589418)
     matching (u16 key, gx, gy); miss -> append (grow 0x1408e5170
     min 0x20 @0x14058945f). Sole caller re-verified @0x140857e50 in
     `0x140855e20`: rcx=lea [r15+0x18538], r8d=[rax+0x10],
     r9d=[rax+0x14], edx=movzwl [r13+0x10] @0x140857e4b - so the
     u16 key is an island template id from the event record.
     Reader hunt (e34_disp178b_out.txt): mod=10 disp32 census over
     .text (3013 candidates across 1005 fns for disps
     0x178/0x180/0x184/0x188) -> only 22 fns touch ALL FOUR fields.
     In the tile-host range (0x14057xxxx-0x14059xxxx) with +0x178:
     589390 (writer), `worldgen_placement_table 0x140584a80`
     (rbp-frame locals +0x178/+0x180/+0x184 pair + quadtree inserts
     0x1408e2840 @0x140587df2/f84, template strings
     "island_41_underwater_mining" @0x140b984a0 read @0x140587e6a,
     "island_37_container_depot" @0x140b98670 @0x140587ffc - frame
     pair, not entry container), 0x140570380/0x140576ed0
     (2 hits each, no 0x180/184/188 co-occurrence), 0x140591820/
     0x140594680/0x140596900/0x1405972f0/0x14059c630 (frame/matrix
     locals, floored by 1.0f init @0x140598aa1-b5 in 5972f0).
     Remaining 12 all-four fns image-wide are other lanes
     (localization table 0x1401f7ce0 giant string regs, vehicle
     tick 0x14048d5b0 @..., world tick 0x1405ebd20, creature render
     0x1406be1b0, etc.) with no 0x270-entry indexing verified.
     Conclusion (bounded negative): entry+0x178 is a write-only
     dedup registry on the static evidence; if a consumer exists
     it is vtable/indirect or via a computed base (entry ptr
     passed as arg, disp on arg reg) - the mod=10 census would
     have caught the latter only if the same fn also touched
     +0x180/+0x184/+0x188, which none in-lane does. PARK for
     Ghidra field-xref; do not re-census.

  2. **Heightfield get/add FULLY VERIFIED (B names stand);
     one wrap-logic bug shape.** `terrain_heightfield_get
     0x140312a90` (527B) + `terrain_heightfield_add 0x140312ca0`
     (867B), full dump e34_hf_full.txt:
     - Mutex at hf+0x78: lock 0x14095e8d0 @0x140312ac9 / unlock
       0x14095e8f4 @0x140312c74 (get); add tail-jmps unlock
       @0x140312ff7. Lock failure -> 0x14095ef7c + int3 (@0x140312c98).
     - Bounds (both): |x|,|z| <= 128000.0 (global 0x140bb4a80) and
       y <= 10000.0 (0x140bb49d0) via comisd/ja -> 0.0f / no-op.
       NaN fails comisd ja -> also rejected (safe).
     - Cell: gx = round-to-nearest(x/1000.0 + 128.0) via
       floor-call 0x1409d97d8 twice (+0.5f @0x140bb413c bias)
       @0x140312b60-bd; then wrap `and $0x800000ff` + sign fixup
       (dec/or 0xffffff00/inc) @0x140312bc2-c25. For gx in
       [0,256] this is identity; for negative inputs it is
       NOT modulo-256 (verified by emulation: -1 -> -1,
       -129 -> -129, -257 -> -1; true %256 would be 255/127/255).
       Reachability: bounds check already rejects |x|>128000
       (gx>256 before +128 bias... x=-128000 -> gx=0 exactly;
       x in (-128000,-127500) -> gx in (0,1) after +0.5 rounding
       -> 0 or 1, never negative). So the broken negative path
       is dead in practice given the bounds gate. Flagged as
       latent (if bounds widened later, negative cells index
       layer[idx] with idx=(gy<<8)+gx potentially negative ->
       OOB read/write vs the 256x256 layer). No patch proposed
       without a bounds change.
     - Layer select (both, duplicated branches): layer_idx =
       floor_div8(gy)*32 + floor_div8(gx) @0x140312c25-40;
       if layer_idx < [hf+0] (count) use layer int [hf+0x60]+1
       else [hf+0x64]+1 (movslq @0x140312c4c/52, ptr =
       [hf + (idx+1)*16] @0x140312c56-5c, i.e. qword ptrs at
       hf+0x08..); cell idx = (gy<<8)+gx @0x140312c42-45;
       val = f32 layer[idx] @0x140312c60.
     - Add: val = max(val+delta, 0.0f) stored to the selected
       layer ONLY (other branch is the else-layer, not both -
       corrects B's "both layer branches" phrasing: the jb/jmp
       splits on layer_idx vs count, each branch writes one
       layer); if delta > 0 append 20B dirty rec
       {gx-128, gy-128, delta, new_val, tag=r9d} @0x140312ebb-c9
       to ring hf+0xc8 (grow 0x1408e3c40 min 0x20 @0x140312ef6,
       div slot @0x140312f10, stride (slot*5)<<2).
     - E8 caller census (e34_hfscan_out.txt): get x3
       (@0x14031455e fn 0x1403144c9 [flows/water?], @0x14048e9af
       vehicle_body_water_terrain_tick 0x14048d5b0,
       @0x140734499 shim 0x140734470 = c_script_operators slot81);
       add x7 (@0x14048f799/f7c4/f82c in 48d5b0 with delta xmm2=0
       touch / computed @0x14048f7e1, @0x1403f279f/66d3 fn
       0x1403f1fa0, @0x14049ff75 fn 0x14049f440, @0x1407943c6 in
       0x140790850 dispatcher). Zero qword refs (direct-only).

  3. **Perf/bug notes (no patch).** (a) Heightfield holds one
     mutex for the full read-modify + dirty-append; vehicle tick
     48d5b0 calls get x1 + add x3 per entry per tick - contention
     shape if many bodies tick threaded (B lane to profile; no
     change proposed). (b) The negative-wrap latent path (finding
     2) is the only correctness shape found; bounds gate makes it
     unreachable today.

- Proposed fixes: none applied (read-only). No new patch proposed
  (wrap fix would be `and $0xff` after bounds, but dead code -
  do not draft). Standing proposals unchanged: s13 sea-floor copy,
  s17-20 dims clamp, s24/s25 list0 alloc count 4.

- Exact next steps for the following session:
  1. PARKED (do not re-census, needs Ghidra/dynamic): host+0x12200
     drain, body+0x238 consumer, entry+0x178 reader (s34 bounded
     negative). All three need Ghidra field-xref or Wine watchpoint.
  2. G/A handoff outstanding (s30/s33): vt 0x140baf030 RTTI name,
     G's cef64f note, 3919b0 flag off-by-one (E settled s33).
     Await G; no E action.
  3. Still open: 49bb80 containers (B lane); definition+0x58 (B);
     sea-floor fix (s13) coordination with G; dims clamp (s17-20)
     and list0 alloc (s24/25) pending human review; editor flag
     byte [[editor+0xe38]] writers (B lane, s32). New E-lane
     candidates if wanted: fn 0x1403144c9 / 0x1403f1fa0 /
     0x14049f440 heightfield callers (water/terrain tick context,
     B lane owns 48d5b0); worldgen table 0x140584a80 template
     strings (island_* placement, E-lane worldgen - unexplored).
     Restore PROGRESS-E sessions 1-12 if transcripts surface;
     keep appending (do not overwrite).

## 2026-12-09 15:35 UTC (session 35)

- What I looked at this session: FOCUS.md, ../GOAL.md, PROGRESS-E sessions
  13-34, SYMBOLS-E/TYPES-E tails, CONFLICTS.md (E rows unchanged),
  REJECTED.txt (0x140790f26 already fixed s29). Took session-34 next
  step 3 candidates: (a) worldgen template table 0x140584a80 (15.7 KB,
  unexplored); (b) heightfield caller helper 0x140314470 (s34 pdata
  head was mid-function); (c) 0x14049f440 sole heightfield_add caller
  outside 48d5b0/790850. No Ghidra/REA per FOCUS; objdump + python/pefile
  (.pdata bounds, E8 caller census, rip-relative string/float decode)
  only. New scratch in /root/stormworks-re/worker-E/: e35_584a80.txt,
  e35_3144c9.txt, e35_49f440.txt, e35_580f00_ctx.txt. Binary SHA-256
  re-verified d854d69835917fc538e1a47216679729d26550ac96f94fead69109d8480c86e0.
  SYMBOLS-E/TYPES-E session-35 blocks appended (last line wins; incl.
  correction of s34 "BOTH layers" wording for 0x140312ca0).

- Concrete findings:

  1. **Worldgen template table `0x140584a80` DECODED (s34 candidate).**
     `tile_template_table_register_tracks_and_named_tiles` (15714B,
     pdata 0x140584a80-0x1405887e2); SOLE E8 caller @0x140581023 inside
     `build_tile_placement_table 0x14057da40` (rcx=r13 host, rdx=r12,
     r8=rdi, r9=rsi + 8 stack args set @0x140580fce-1020, incl. two
     stack strings at [rbp+0x18]); zero qword refs.
     - Phase 1 (59 registrations): each repeats the MSVC-string idiom
       (alloc 0x14017ca10 @0x140584ae6, memcpy 0x1409a1120 @0x140584b00)
       then calls `0x140576ff0` (template register helper;
       rcx=&stack param at rbp-0x60, rdx=host entry at host+0x28*k,
       r8=&string, r9d=type, three stack flag bytes =1, stack arg =
       &id_slot at rbp-0x68) @0x140584b31, inserts the result via
       `0x14058aee0(0x1408b9960(...))`, frees string + param buffers
       (0x1409b6ac0 @0x140584b57/68). Census: 48 track templates
       (track_straight, track_bridge_*, track_diagonal_*,
       track_curve_*_rot_0..3, *_variant_*, *_fork_* families; r9d
       types 2/4/6 seen, first entry r9d=15 via `lea 0xf(%r14)` where
       r14=0) + 11 named tiles (arctic_tile_32, island_33_tile_04,
       island_41_underwater_mining, island_37_container_depot,
       arctic_island_oil_refinery, arctic_island_shipbreaking,
       mega_island_0_4, mega_island_8_0, arid_island_21_15,
       island_33_tile_end_2, mainland_container_depot; r9d=4).
     - Phase 2 (11 quad inserts @0x1405777b0-family): for each named
       tile, fresh 0x28 node (alloc 0x14095ca68 @0x1405873b0) storing
       the id + name-string ptr, dedup probe by name compare
       (0x1409a1850 @0x1405873f2, len gate [entry+0x18] @0x1405873dd,
       entries stride 40B `lea (%rdx,%rdx,4)<<3` @0x140588755-59),
       then quadtree insert `0x1408e2840` @0x14058748b with a stack
       key {int @rbp+0x130, int @rbp+0x134} (cmovs -128 @0x14058744f/463).
     - Tail: if r14d!=0 free(host) @0x14058872f, else zero the out
       struct; frame locals at rbp+0x178/+0x180/+0x184 are the phase-2
       key/node slots (this is the s34 "frame pair" hit - confirmed
       local, not entry+0x178).
     - Perf note (no patch): 70 string alloc+copy+free pairs at world
       load, negligible; the expensive scatter (69x 0x140577bc0) is in
       the caller 57da40, not here. Entry layout recorded in TYPES-E s35.

  2. **Heightfield sample helper entry CORRECTED: true entry is
     0x140314470 (pdata 0x1403144c9 is mid-function).**
     `terrain_point_surface_sample` (562B+fragment to 0x1403146fb;
     prologue @0x140314470, sub $0xa0 @0x14031447f). pdata entry
     0x1403144c9 begins mid-body (`mov %rdi,0xc0(%rsp)`) - s34's
     "fn 0x1403144c9" label is the interior label. True entry init
     *out=1.0f @0x1403144aa; cached-arg fast path ([rsp+0xf8]!=0 ->
     *out_cached=cached+0x30 @0x1403144bd-c1, jmp end). Else point
     doubles @[rsp+0xe0] {x@+0,y@+8,z@+0x10}: probe 0x1402bdfd0
     @0x14031451a, comisd y vs height @0x140314537.
     - Branch A (y>h) @0x140314543: heightfield_get 0x140312a90
       @0x14031455e on {x,z}; writes h@+0x20, h+20.0f (global
       0x140bb4b50)@+0x40, 20.0f imm @+0x24; wave helper 0x1402c3af0
       @0x140314582; float chain (identifiers: 29.0 @0x140bb4b88,
       8.0 @0x140bb4a88, -1.0 @0x140bb50b0, 0.001 @0x140bb3d78,
       30.0 @0x140bb4b98, 60.0 @0x140bb4be8) -> [rbx+8].
     - Branch B (y<=h) @0x1403145f9: [rbx]=1e6f (0x49742400),
       [rbx+4]=xmm6(1.0), +15.792f (0x140bb4b2c), +4.2f (0x140bb4910),
       +0.008f (0x140bb3dc4); surface fn 0x1402c3be0 @0x140314646;
       0x140310740 @0x1403146b5; result clamped >=0.01f (0x140bb3dd8)
       via maxss @0x1403146be -> *out.
     - Common tail: spatial scanner `0x140311f10` @0x1403146d3 (same
       helper B uses in 48d5b0).
     - E8 callers (5, census s35): @0x1403f25ec/447a/6611 (inside the
       23 KB fn 0x1403f1fa0), @0x14049fa34 (finding 3), @0x1407729fa.

  3. **0x14049f440 = quadtree surface-to-heightfield applier (s34
     candidate decoded).** `terrain_quadtree_apply_surface_to_`
     `heightfield` (3172B, pdata 0x14049f440-0x1404a00a4); sole E8
     caller @0x14049f3d1 (rcx=rdi, rdx=r13, r8=[rbp-8], r9=[rbp-0x10],
     stack eax=[rbp+0x260]). Structure: 3-level ptr-ring walk
     (host+0x220 ring divl @0x14049f501, gate [elem+0x10]>idx
     @0x14049f50b; sub-ring divl @0x14049f538; leaf 24B elems
     (slot*3)<<3 @0x14049f57f gated [leaf->first+8]==0 @0x14049f58d
     jne-skip, shift-remove loop @0x14049f5b0-f9). Per leaf: sample
     0x140314470 @0x14049fa34, probe 0x1402bdfd0 @0x14049fb51, matrix
     helpers 0x1402ed970/@0x14049fada, 0x1402eda10/@0x14049faee,
     0x1402edb70/@0x14049fd3f, 0x1402edaf0/@0x14049fd7c (generic
     families, 26/11/17/36 image-wide callers - no E rename), emit
     0x1402ef8a0 x2 @0x14049ff15/20. Then heightfield_add 0x140312ca0
     @0x14049ff75 (rcx=[rsp+0x68]=[rbp+0x240] heightfield,
     rdx=&stack point ([rbp-0x50] or [rbp-0x30] chosen by slot gates
     [rsp+0x58]/[rsp+0x70] @0x14049ff2d-61), xmm2=delta xmm9 negated
     via xorps 0x140bb6380 @0x14049ff40 on the [rsp+0x58]==0 path,
     r9d=[rbp+0x248] tag). Guard @0x14049ff25: ucomiss delta==0 ->
     je skip-add @0x14049ff2b (also skipped when both slots set).
     Outer loop r15d < [host+0x230] @0x14049f4d1, jb back @0x14049ffd1.
     Perf shape (no patch): three divl probes per ring node re-walked
     per leaf - same O(nodes) re-probe pattern as s14 overlap test;
     B/vehicle-tick lane owns profiling. Note: this is the ONLY
     heightfield_add caller outside 48d5b0 (x3), 790850 dispatcher,
     and the 23 KB fn 0x1403f1fa0 (x2 - not decoded; B lane).

  4. **Correction logged (SYMBOLS-E s35): s34 line for 0x140312ca0
     said "val stored BOTH layers"; s34 PROGRESS finding 2 (correct)
     says SELECTED layer only. SYMBOLS-E now corrected (last line
     wins); PROGRESS s34 text stands as written.**

- Proposed fixes: none applied (read-only). No new patch proposed.
  Standing proposals unchanged: s13 sea-floor copy, s17-20 dims
  clamp, s24/s25 list0 alloc count 4 (all pending human review).

- Exact next steps for the following session:
  1. PARKED (do not re-census, needs Ghidra/dynamic): host+0x12200
     drain, body+0x238 consumer, entry+0x178 reader (s34 bounded
     negative stands; s35 confirms 584a80 frame locals are unrelated).
  2. G/A handoff outstanding (s30/s33/s34): vt 0x140baf030 RTTI name,
     G's cef64f note, 3919b0 flag off-by-one (E settled s33). Await G.
  3. Still open: 49bb80 containers (B lane); definition+0x58 (B);
     sea-floor fix (s13) coordination with G; dims clamp (s17-20) and
     list0 alloc (s24/25) pending human review; editor flag byte
     [[editor+0xe38]] writers (B lane, s32). Remaining unexplored
     E-lane heightfield caller: 23 KB fn 0x1403f1fa0 (3x sample +
     2x add) - large, B lane better placed. Restore PROGRESS-E
     sessions 1-12 if transcripts surface; keep appending (do not
     overwrite).

## 2026-12-09 15:32 UTC (session 36)

- What I looked at this session: FOCUS.md, ../GOAL.md, PROGRESS-E sessions
  13-35 (full arc re-read), SYMBOLS-E/TYPES-E tails, CONFLICTS.md (E rows
  unchanged), SYMBOLS-B heightfield lines 164-168 (B names retained).
  Took session-35 next step 3's E-lane heightfield thread (fn 0x1403f1fa0
  handed to B; instead decoded its heightfield-adjacent neighbours and the
  dirty-ring lifecycle). No Ghidra/REA per FOCUS; objdump + python/pefile
  (.pdata bounds, E8 caller census over e28_fulltext.txt, disp32-modulo scan,
  rip-relative float decode) only. New scratch in /root/stormworks-re/worker-E/:
  e36_hf_dirty_scan.py/_out.txt, e36_hf_dirty2.py, e36_313000.txt (0x140313010 +
  0x140313370 head/tail), e36_shim313010.txt, e36_5ecc.txt. Binary SHA-256
  re-verified d854d69835917fc538e1a47216679729d26550ac96f94fead69109d8480c86e0.
  SYMBOLS-E/TYPES-E session-36 blocks appended (last line wins).

- Concrete findings:

  1. **NEW SETTER FOUND: `terrain_heightfield_set 0x140313010` (856B).**
     Same object/mutex (hf+0x78 lock 0x14095e8d0 @0x140313055, fail ->
     0x14095ef7c int3 @0x140313362), same bounds (|x|,|z|<=128000.0
     0x140bb4a80 @0x1403130bb-c7, y<=10000.0 0x140bb49d0 @0x140313095,
     low-side -128000.0 0x140bb5410 @0x1403130a3) and same cell math
     (round(x/1000+128): divsd 1000.0 @0x140bb4938, floor-call 0x1409d97d8 x4,
     +0.5 bias 0x140bb413c @0x1403130f4-153, +128.0f 0x140bb4c40, identical
     and-0x800000ff wrap @0x140313170/19f) as get/add (s34) - so the s34
     latent negative-wrap note applies here too (still dead behind bounds).
     New value = max(value, 0.0) stored to the SELECTED layer only
     @0x1403131fd (idx<[hf+0] branch, layer ptrs via [hf+0x60]+1) /
     @0x1403132a2 (else branch [hf+0x64]+1) - same selected-layer discipline
     corrected in s35 for add. If value>0 (`comiss` @0x140313202/2a7) it
     appends a 20B dirty record into hf+0xc8 exactly like add, but with
     tag = -1 always (`movl $0xffffffff,0x10(elem)` @0x140313287/32c) and
     gx-128/gy-128 via `lea -0x80` @0x1403131ce/d2. Sole E8 caller is the
     new shim below. Signature `(void* hf, double* pos, float value_xmm2)`.

  2. **NEW BAKE FN + UPLOAD HELPER: `terrain_heightfield_bake_mesh
     0x140313370` (1937B) / `terrain_heightfield_upload_mesh 0x140314080`
     (994B).** Bake: if [grid+0x74]!=0 (changed flag) it first calls upload
     @0x1403133b9; reads layer count [grid+0] - if >=0x400 it swaps the two
     layer-index ints ([hf+0x60]<->[hf+0x64] @0x1403133cd-d7), memsets the
     retiring layer (0x40000B via 0x1409a0e90 @0x1403133ec) and rotates the
     index triple; multiplies count by 1/1024 (f32 global 0x140bb3d74 =
     0.0009765625 @0x140313444-51 -> [grid+4]); loads a 4x4 float matrix from
     globals 0x140bb5d10/0x140bb5d20 (values 0.0003125/0.000625/0.99625
     matrix, decoded this session via pefile) @0x140313456-74; per-cell
     loops (ecx 0..3 quadrant mangling @0x140313479+, `cmp $3` @0x14031354d)
     append 20B dirty records with tag=-1 into hf+0xc8 (lea 0xc8(%r13),%rbx
     @0x14031385e, grow 0x1408e3c40 @0x14031387f, div @0x14031389f, movups
     from stack words @-0x41(%rbp) @0x1403138a9-ad, tag -1 @0x1403138b1),
     then bakes a 0x100-byte texture: alloc (256+0x40) @0x1403138e9 via
     0x1409b6adc, per cell computes clamp(*0.001 (0x140bb3d78) vs 1.0
     (0x140bb434c) via maxss/minss @0x14031394d-61) *255.0 (0x140bb4c74)
     -> byte store @0x140313951 loop. Bake takes NO mutex (no 0x14095e8d0
     call in the fn) unlike get/add/set. Upload helper: allocs 0x10000-byte
     buffer (0x1409b6adc @0x140313ee8, memset 0 @0x140313f08), inserts prior
     layer ptrs as holders via 0x1408f4750 (@0x140313f48/f83/fbe) and zeroes
     [grid+0x30/+0x38/+0x40...], then three calls to 0x14020fba0
     (@0x140313fed/015/03d) with 0x100/0x100 dims and stack mode 2 - D3D
     texture-upload shape; frees buffer. Sole E8 callers: bake <- 0x140313370
     head; upload <- only bake (verified by full-text E8 census).

  3. **SCRIPT SHIM PAIR COMPLETE: `c_script_operators::heightfield_set_shim
     0x1407344b0` (54B).** Copies the r8 point doubles to stack
     (@0x1407344b4-c6: movups + movsd 0x10), rcx=[this+0x10]+0xbb3f0
     (@0x1407344b8/c7), xmm2=xmm3 (@0x1407344ce `movaps %xmm3,%xmm2`), calls
     terrain_heightfield_set @0x1407344dc. Exact sibling of the get shim
     0x140734470 (@0x140734499 -> terrain_heightfield_get). This pins the
     heightfield object at world/host+0xbb3f0 for both directions. Bake's
     sole caller is world_tick_all_systems @0x1405ecc49 with rcx=r13+0xbb3f0
     (same object) - consistent.

  4. **WORLD-TICK DRAIN+APPLY HALF DECODED - but it drains a DIFFERENT ring.**
     In `world_tick_all_systems 0x1405ebd20` (G name retained) at
     @0x1405ecbac-ecf8 (after the s29 tag34 damage fan-out): gate byte
     [rbp+0x2f8] movzbl -> esi @0x1405ecbee (skip-if-nonzero branch
     @0x1405ecd24 jne 0x1405ecd66); locks host+0xbb468 mutex (rdi=lea
     @0x1405ecbfc, lock @0x1405ecc1a, fail -> 0x1405ef20c); then calls
     terrain_heightfield_bake_mesh 0x140313370 (rcx=r13+0xbb3f0, rdx=[rbp-0x50])
     @0x1405ecc49. THEN it drains a 20B ring at host+0xbb4b8
     {buckets@+0xbb4b8 cap@+0xbb4c0 off@+0xbb4c4 size@+0xbb4c8}: loop
     `cmp %ebx,0xbb4c8` @0x1405ecc50/b4, slot = (off+idx)%cap via
     `divl 0xbb4c0(%r13)` @0x1405ecc75, elem = buckets+(slot*5<<2)
     (@0x1405ecc85-89), tag=[elem+0x10] -> stack [rsp+0x20] @0x1405ecc8d-99,
     floats [elem+0xc]=xmm3/[elem+8]=xmm2 @0x1405ecc9e-a5, vcall *0x260 on
     [[rbp+0x80]()]+0x260 @0x1405eccaf; after the loop frees buckets
     (0x1409b6ac0 @0x1405eccd5) and zeroes the header (@0x1405eccdc-ea),
     unlocks (0x14095e8f4 @0x1405eccf8). CRITICAL DISTINCTION: this ring at
     host+0xbb4b8 is NOT the heightfield's hf+0xc8 dirty ring (separate host
     offset, same 20B elem layout {gx,gy,delta,new,tag}). Full-text census
     for 0xbb4b8/0xbb4c0/0xbb4c4/0xbb4c8 disp32 hits exactly the drain block
     above and nothing else (10 instructions, all @0x1405eccxx) - so this host ring
     has no other static writer found; its producer is presumably also
     indirect (computed base). The hf+0xc8 ring's consumer remains unfound:
     bake APPENDS to it (finding 2) and no function was found reading
     [+0xd0] cap / [+0xd8] size with a stride-20 walk (div-by-0xd0 census:
     36 hits, all in unrelated fns - 0x1402e3da9/38e2be/38fxxx microprocessor
     grid, 0x14048cd37, 0x1404c92fe+ vehicle body; none near a heightfield
     base; grow-caller census: only 0x140312ef6/f9c (add), 0x14031325a/2ff
     (set), 0x14031387f (bake), 0x140670ddd (5116?? other TU) use 8e3c40 with
     0xc8 proximity). Hypothesis for a human: hf+0xc8 dirty records are
     consumed inside bake's own per-cell loops (which re-read layer cells,
     not the ring) or by a Ghidra-visible field xref - PARKED for
     Ghidra/dynamic like the other three queues; do NOT re-census.

  5. **Perf/bug notes (no patch).** (a) Bake appends one 20B dirty record per
     cell per bake into hf+0xc8 with no static shrink path found for that
     ring (the host+0xbb4b8 ring beside it IS freed each tick) - IF a
     runtime trace shows [hf+0xd8] monotonic over a session with frequent
     heightfield edits, that is the same unbounded-growth shape as the
     s30 host+0x12200 candidate; do not draft bytes without the trace.
     (b) Bake takes no mutex while get/add/set do - if bake runs on the
     world thread while script shims mutate the same layers, there is a
     torn-read shape; reachability unproven (bake's only caller is the
     tick, shims are Lua-thread) - flagged for B/human, no claim.

- Proposed fixes: none applied (read-only). No new patch proposed.
  Standing proposals unchanged: s13 sea-floor copy, s17-20 dims clamp,
  s24/s25 list0 alloc count 4 (all pending human review). New candidate
  (NOT drafted): hf+0xc8 drain/shrink beside bake, pending runtime trace
  (finding 5a).

- Exact next steps for the following session:
  1. PARKED (do not re-census, needs Ghidra/dynamic worker): host+0x12200
     drain, body+0x238 consumer, entry+0x178 reader, hf+0xc8 dirty-ring
     consumer (s36 bounded negative stands: grow/div censuses exhausted).
  2. G/A handoff outstanding (s30/s33/s34): vt 0x140baf030 RTTI name, G's
     cef64f note, 3919b0 flag off-by-one (E settled s33). Await G.
  3. Still open: 49bb80 containers (B lane); definition+0x58 (B);
     sea-floor fix (s13) coordination with G; dims clamp (s17-20) and
     list0 alloc (s24/25) pending human review; editor flag byte
     [[editor+0xe38]] writers (B lane, s32). Remaining unexplored E-lane
     heightfield caller: 23 KB fn 0x1403f1fa0 (3x sample + 2x add) - large,
     B lane better placed. Restore PROGRESS-E sessions 1-12 if transcripts
     surface; keep appending (do not overwrite).

## 2026-12-09 15:30 UTC (session 37)

- What I looked at this session: FOCUS.md, ../GOAL.md, PROGRESS-E sessions
  13-36 (e36_5ecc.txt + e36_313000.txt re-verified), SYMBOLS-E/B/G tails,
  TYPES-E tail, CONFLICTS.md (E rows unchanged), REJECTED.txt (0x140790f26
  line still listed stale - already fixed s29, no action). Took session-36
  findings 4/5: the heightfield dirty-ring (hf+0xc8) consumer hunt. No
  Ghidra/REA per FOCUS; objdump + python/pefile (E8 census over
  e28_fulltext.txt, vtable qword parse, frame-offset arithmetic) only.
  New scratch in /root/stormworks-re/worker-E/: e37_scan.py/_out.txt,
  e37_313370_full.txt, e37_739140_slot260.txt, e37_5bcfe0_full.txt,
  e37_313010_full.txt, e37_312ca0_full.txt. Binary SHA-256 re-verified
  d854d69835917fc538e1a47216679729d26550ac96f94fead69109d8480c86e0.
  SYMBOLS-E/TYPES-E session-37 blocks appended (last line wins).

- Concrete findings:

  1. **s36 CORRECTION - the "separate ring" IS hf+0xc8; the consumer was
     already decoded (s36 finding 4 mis-identified the offsets).**
     Heightfield object at world+0xbb3f0 (shims 0x140734470 @0x140734487
     `add $0xbb3f0` / 0x1407344b0). hf+0xc8 buckets == world+0xbb4b8
     (0xbb3f0+0xc8), cap 0xd0==0xbb4c0, off 0xd4==0xbb4c4, size
     0xd8==0xbb4c8, mutex hf+0x78 == world+0xbb468. The drain in
     `world_tick_all_systems 0x1405ebd20` @0x1405ecc50-cf8 walks exactly
     that header (cmp/divl/stride-20 sites @0x1405ecc50/75/85-89), so
     s36's "no function reads [+0xd0]/[+0xd8]" was wrong by base
     arithmetic: the reader addresses the same fields via the WORLD base
     (disp32 0xbb4c0/0xbb4c8, 3/2 hits - e37_scan_out.txt), which the
     hf-relative disp32 census (0xd0/0xd8) could not see. Full-text census
     this session confirms these are the ONLY disp32 users of
     0xbb4b8/0xbb4c0/0xbb4c4/0xbb4c8/0xbb468 in the image (all inside the
     one drain block), and `lea 0xbb3f0` has 9 sites (bake call + 8
     others in 5ebd20/5e737b/5f1cb7/7729af/89b7df - not decoded here).

  2. **Drain semantics (every world tick, ungated).** Block
     @0x1405ecbac-ecf8: lock hf mutex (lea world+0xbb468 @0x1405ecbfc,
     call 0x14095e8d0 @0x1405ecc1a, fail -> 0x1405ef20c); call
     `terrain_heightfield_bake_mesh 0x140313370` (rcx=world+0xbb3f0
     @0x1405ecc3e, rdx=[rbp-0x50]) @0x1405ecc49; THEN drain the same ring:
     loop ebx < size (cmp [world+0xbb4c8] @0x1405ecc50/b4), slot =
     (off+ebx)%cap (divl [world+0xbb4c0] @0x1405ecc75), elem =
     buckets+(slot*5<<2) (@0x1405ecc85-89): tag=[elem+0x10] -> stack
     [rsp+0x20] (@0x1405ecc99), xmm2=[elem+8] (delta), xmm3=[elem+0xc]
     (new_val), rdx=elem ptr, rcx=[rbp+0x80] holder, `call *%r10`
     @0x1405eccaf where r10=[*holder_vt+0x260] loaded @0x1405ecc60-63;
     after the loop frees buckets (0x1409b6ac0 @0x1405eccd5) and zeroes
     the header (buckets/cap @0x1405eccdc/e3, off+size qword
     @0x1405eccea), unlocks @0x1405eccf8. The [rbp+0x2f8] gate byte
     (movzbl @0x1405ecbee) does NOT guard bake/drain/free - its
     skip-if-nonzero branch @0x1405ecd24 jumps to 0x1405ecd66, AFTER the
     whole block (it gates only the subsequent 0x1402c2d20 block).
     Producers into hf+0xc8 re-verified this session: add
     0x140312ca0 (grow @0x140312ef6/f9c, tag=r9d), set 0x140313010
     (grow @0x14031325a/2ff, tag=-1 @0x140313287/32c), bake-tail
     0x140313370 (grow @0x14031387f, tag=-1 @0x1403138b1, cell-changed
     gate ucomiss/je @0x14031381a-1f). Because bake runs BEFORE the drain
     in the same locked block, bake's own records are drained the same
     tick - s36 finding 5a (unbounded growth) and 5b (bake torn-read:
     bake takes no mutex itself but its sole caller holds hf+0x78 across
     bake+drain, lock @0x1405ecc1a/unlock @0x1405eccf8) are both
     SUPERSEDED. Do not re-census hf+0xc8.

  3. **Consumer identified: `c_script_operators::broadcast_on_oil_spill
     0x140739140` (slot76, +0x260) -> `script_fire_on_oil_spill
     0x1405bcfe0` -> Lua `onOilSpill`.** Holder provenance (frame math
     verified): 5ebd20 saves rcx=[rbp+0x308] to [rbp+0x80] @0x1405ebdce;
     callee rbp = entry_rsp-0x2b8, so [rbp+0x308] = caller_rsp+0x48 =
     the sole caller 7425a0's store `[rsp+0x48]=r14` where
     `r14=lea 0x8(%r15)` (world+8) @0x14074625e, passed at
     @0x14074629b to 5ebd20 @0x1407462cb. ([rbp+0x2f8]=caller+0x38=cl
     flag byte from [world+0x49c] cmp @0x140746269; [rbp+0x300]=caller
     +0x40=rdi=[world+0x480] - corroborates the mapping.) world+8 is the
     embedded c_script_operators inside the simulation holder (B:
     0x1407418a0 sets vt 0x140b1d128 at holder+8 @0x1407418b6-bd;
     word-verified this session: `[vt 0x140b1d128 + 0x260] =
     0x140739140`, slots 0x270/0x280 = heightfield shims 7344b0/734470).
     Slot76 body (0x140739140-1dd): host=[this+0x10], loops the VM ptr
     ring at host+0x188 {buckets/cap@+0x190/off@+0x194/size@+0x198}
     (divl @0x140739192), per VM calls 0x1405bcfe0(vm+0x18, ...) -
     twin of slot2 broadcast_on_vehicle_damaged 0x140726e60 (same ring).
     0x1405bcfe0 builds Lua args (0x1408d5520 appends) and looks up
     handler "onOilSpill" (0x140b9fce8) via 0x1401e6070 @0x1405bd11d
     (absent -> [obj+0x78]=5 @0x1405bd188) - twin of
     script_fire_on_vehicle_damaged 0x1405bcc60 ("onVehicleDamaged",
     r2 virtual_608 label for 739140 corroborates the slot).

  4. **BUG SHAPE: gy ([elem+0x4]) is dropped; Lua gets gx twice.**
     Drain loads only [elem+0] (via rdx=elem ptr, read as [r14] inside
     slot76), [elem+8], [elem+0xc], [elem+0x10]. Inside slot76, r8d
     (tag copy in r8 at drain call) and r9 (buckets base) are NEVER read;
     tag arrives via stack arg5 ([rsp+0x20] -> ebp=[rsp+0x80] in slot76
     -> stack arg to 5bcfe0). In 5bcfe0 the Lua args are: (double)edx
     @0x1405bd026-3a, (double)[rbp+0x2c] @0x1405bd042-57, (double)delta,
     (double)new_val, then tag (tag1/-1-object if tag==-1 @0x1405bd0ad,
     else tag4 int @0x1405bd0c8). [rbp+0x2c] is the 5th-arg spill slot -
     in slot76's call it receives ebp=tag?? No: slot76 sets only
     [rsp+0x20]=ebp before its call, and 5bcfe0's frame puts that at
     [rbp+0x40+0x2c-relative]?? Precisely: 5bcfe0 reads [rbp+0x2c] for
     arg2 and [rbp+0x40] for the tag test (@0x1405bd096). Slot76 passes
     arg1=edx=gx, arg2 slot=[rsp+0x20]=tag(ebp), xmm2/xmm3 floats. So
     Lua arg2 = tag-as-double-converted-int (movd [rbp+0x2c] ->
     cvtdq2pd), NOT gy. Compare the twin: slot2's bridge passes the full
     voxel triple ptr in r8 and 5bcc60 reads [rsi+0]/[rsi+4]/[rsi+8] as
     three separate doubles (@0x1405bccca/e6/03) - correctly. The oil
     path's arg2 is therefore WRONG (tag value masquerading as the
     second coordinate; for add/set/bake records tag is r9d/-1, so
     scripts see gy = tag). Whether Lua `onOilSpill` handlers expect
     (gx, gy, delta, new, tag) is a script-lane (G/I) judgement, but the
     drop is proven in the bridge: [elem+0x4] is read NOWHERE in
     5ebd20-drain -> 739140 -> 5bcfe0. Flagged as proposed fix (b);
     do not apply without handler-signature confirmation.

- Proposed fixes (read-only; not applied):
  (a) NONE for growth: s36's hf+0xc8 drain/shrink candidate is WITHDRAWN
      (finding 2: drain+free every tick under the hf mutex). Standing
      proposals unchanged: s13 sea-floor copy, s17-20 dims clamp,
      s24/s25 list0 alloc count 4 (all pending human review).
  (b) NEW CANDIDATE (script-lane confirm first): forward gy in the
      heightfield dirty drain. In `world_tick_all_systems 0x1405ebd20`
      drain loop, load r8d=[elem+0x4] (gy) instead of / in addition to
      the tag copy @0x1405ecc8d, and make slot76 `0x140739140` forward
      r8d as the second Lua arg to 0x1405bcfe0 (mirroring slot2's r8
      triple-ptr forwarding @0x140726ed1 -> 0x1405bcc60). Byte-level
      sketch (for a human; needs handler re-verification): change
      `mov 0x10(%rdx),%r8d` @0x1405ecc8d to `mov 0x4(%rdx),%r8d` and in
      0x140739140 pass r8d through to the per-VM call (currently r8 is
      dead). Risk: if shipped Lua handlers were written against the
      broken signature (arg2=tag), fixing changes handler-visible values;
      confirm against rom/ Lua examples first. Do NOT draft bytes here.

- Exact next steps for the following session:
  1. PARKED (do not re-census, needs Ghidra/dynamic worker): host+0x12200
     drain, body+0x238 consumer, entry+0x178 reader. hf+0xc8 is CLOSED
     (s37 finding 2) - do not re-open; only the gy-drop fix (b) above
     remains, pending script-lane (G/I) handler confirmation.
  2. G/A handoff outstanding (s30/s33/s34): vt 0x140baf030 RTTI name,
     G's cef64f note, 3919b0 flag off-by-one (E settled s33). Await G.
     New this session for G: slot76 broadcast_on_oil_spill /
     script_fire_on_oil_spill names (Lua lane to confirm; SYMBOLS-E s37).
  3. Still open: 49bb80 containers (B lane); definition+0x58 (B);
     sea-floor fix (s13) coordination with G; dims clamp (s17-20) and
     list0 alloc (s24/25) pending human review; editor flag byte
     [[editor+0xe38]] writers (B lane, s32). Remaining unexplored
     E-lane heightfield caller: 23 KB fn 0x1403f1fa0 (3x sample + 2x add) -
     large, B lane better placed. Restore PROGRESS-E sessions 1-12 if
     transcripts surface; keep appending (do not overwrite).

## 2026-12-09 15:32 UTC (session 38)

- What I looked at this session: FOCUS.md, ../GOAL.md, PROGRESS-E sessions
  13-37 (full arc re-read), SYMBOLS-E/TYPES-E tails, CONFLICTS.md (E rows
  unchanged: 0x140391620/16f0/19b0 vs G, 0x1402e4360 vs J), REJECTED.txt
  (0x140790f26 stale-fixed s29). Took session-37 finding 4 (claimed gy drop
  in heightfield dirty drain + proposed fix (b)) and verified it end-to-end
  with fresh objdump + frame arithmetic + shipped Lua handler check. No
  Ghidra/REA per FOCUS. New scratch in /root/stormworks-re/worker-E/:
  e38_739140_slot76.txt, e38_5bcfe0_fire.txt, e38_726e60_slot2.txt,
  e38_5bcc60_fire.txt, e38_drain.txt. Binary SHA-256 re-verified
  d854d69835917fc538e1a47216679729d26550ac96f94fead69109d8480c86e0.
  SYMBOLS-E/TYPES-E session-38 correction blocks appended (last line wins).

- Concrete findings:

  1. **Session-37 finding 4 REFUTED - gy IS forwarded; proposed fix (b)
     must NOT be applied.** Frame math (Win64 ABI, verified against fresh
     dumps):
     - Drain @0x1405ecc8d-a5: r8d=[elem+0x10] tag copy, [rsp+0x20]=tag
       (arg5), xmm2=[elem+8]=delta, xmm3=[elem+0xc]=new_val, rdx=elem ptr
       (lea (%r9,%rax,4) @0x1405ecc89), rcx=holder -> slot76 0x140739140.
     - 739140 entry frame (push r14 + sub 0x50, rsp=E-0x58): arg5 at
       [E+0x28]=[rsp+0x80] @0x140739161 -> ebp=tag. Loop writes [rsp+0x20]
       =ebp (@0x14073918e) = E-0x38. Callee entry E2=E-0x60, so slot is
       E2+0x28=arg5 (correct). `mov (%r14),%rdx` @0x1407391a9 encoding
       49 8b 16 is a 64-BIT load: rdx={gx low32 @+0, gy high32 @+4} as one
       qword. rcx=VM+0x18, xmm2/xmm3 copies of delta/new_val.
     - 5bcfe0 frame (push rbp,rdi,r14; rbp=E2-24=E-0x78): prologue spills
       `mov %rdx,0x10(%rsp)` @0x1405bcf ea while rsp==E2, so
       [E2+0x10..0x18)=rdx qword. Lua arg1 = movd %edx (@0x1405bd026)=gx.
       Lua arg2 = `movd 0x2c(%rbp)` (@0x1405bd042) = [E2+0x14] = HIGH dword
       of spilled rdx = gy. Tag test `mov 0x40(%rbp)` (@0x1405bd096) =
       [E2+0x28]=arg5 (correct). So Lua args are (gx, gy, delta, new_val,
       tag) as intended. The forwarding is fragile (depends on the
       spill-shadow overlap) but correct.
     - Entry r8 (tag copy) / r9 (buckets base) are inherited through the
       739140 loop (divl writes eax/edx only; r8/r9 untouched) and never
       read in 5bcfe0 (grep: only later r8 writes @0x1405bd0f7/112/15d) -
       dead, as s37 said, but irrelevant: tag arrives via arg5 slot and gy
       via the rdx qword. S37's error was calling the rdx load 32-bit
       (gx only) and mis-mapping [rbp+0x2c] to the tag slot.
     - Twin check: slot2 0x140726e60 forwards r8=triple ptr + r9d + [rsp+0x20]
       to 0x1405bcc60 (edx=object id @0x140726e87, reads [rsi+0/4/8]
       explicitly @0x1405bccca/e6/03) - different mechanism, same correct
       result. The oil path's spill trick is a compiler artefact of passing
       the 64-bit pair, not a bug.

  2. **Shipped handler confirms signature.** `rom/data/missions/
     default_mission_locations/script.lua:2802`
     `function onOilSpill(x, z, delta, amount, v_id)` uses `z` as the
     second spill-grid index (`oil_spills[x][z]`, adjacency `x+i`/`z+j`)
     and `amount` vs 1000.0 gate - exactly (gx, gy, delta, new_val, tag).
     If arg2 were tag (s37 claim), x/z indexing would be nonsense and the
     shipped handler would break; it does not. Other missions' scripts
     (default_ai etc.) define no onOilSpill (grep empty) - handler is
     mission-local, E makes no wider Lua-compat claim.

- Proposed fixes (read-only; not applied):
  (a) **WITHDRAWN: session-37 fix (b) (forward gy via `mov 0x4(%rdx),%r8d`
      @0x1405ecc8d + r8d pass-through in 0x140739140).** Do NOT apply - gy
      already reaches Lua correctly (finding 1); the sketched bytes would
      break the working spill path and change nothing observable except
      risk. No replacement patch proposed.
  Standing proposals unchanged: s13 sea-floor copy, s17-20 dims clamp,
  s24/s25 list0 alloc count 4 (all pending human review).

- Exact next steps for the following session:
  1. PARKED (do not re-census, needs Ghidra/dynamic worker): host+0x12200
     drain, body+0x238 consumer, entry+0x178 reader. hf+0xc8 CLOSED incl.
     gy (s38) - do not re-open; s37 fix (b) withdrawn above.
  2. G/A handoff outstanding (s30/s33/s34): vt 0x140baf030 RTTI name,
     G's cef64f note, 3919b0 flag off-by-one (E settled s33). Await G.
     New s38 note for G: slot76 broadcast / script_fire_on_oil_spill
     signatures corrected (arg2=gy via spill); SYMBOLS-E s38 lines win.
  3. Still open: 49bb80 containers (B lane); definition+0x58 (B);
     sea-floor fix (s13) coordination with G; dims clamp (s17-20) and
     list0 alloc (s24/25) pending human review; editor flag byte
     [[editor+0xe38]] writers (B lane, s32). Remaining unexplored
     E-lane heightfield caller: 23 KB fn 0x1403f1fa0 (3x sample + 2x add) -
     large, B lane better placed. Restore PROGRESS-E sessions 1-12 if
     transcripts surface; keep appending (do not overwrite).

## 2026-12-09 15:33 UTC (session 39)

- What I looked at this session: FOCUS.md, ../GOAL.md, PROGRESS-E sessions
  13-38 (full arc re-read), SYMBOLS-E/TYPES-E tails, CONFLICTS.md (E rows
  unchanged: 0x140391620/16f0/19b0 vs G, 0x1402e4360 vs J), REJECTED.txt
  (0x140790f26 stale-fixed s29; B ptr_... lines only otherwise),
  PROGRESS-B tail (15:16/15:20 entries: B's Ghidra reports on
  `0x1403f1fa0`). Took session-38 next step 3's remaining E-lane
  heightfield caller: fn `0x1403f1fa0` (3x sample + 2x add per s34/s35)
  and B's claim that it is a 305-byte jump-table dispatch. No Ghidra/REA
  per FOCUS; objdump + python/pefile (.pdata bounds, vtable qword parse,
  rip-relative float decode, E8 caller census over e28_fulltext.txt)
  only. New scratch in /root/stormworks-re/worker-E/: e39_pdata.py /
  e39_out.txt, e39_3f1fa0_head.txt, e39_ctx_0x1403f25ec.txt /
  e39_ctx_0x1403f447a.txt / e39_ctx_0x1403f6611.txt. Binary SHA-256
  re-verified d854d69835917fc538e1a47216679729d26550ac96f94fead69109d8480c86e0.
  SYMBOLS-E session-39 block appended (last line wins); TYPES-E not
  appended (no new struct layouts; water-slot107 identity recorded in
  SYMBOLS-E only).

- Concrete findings:

  1. **`0x1403f1fa0` IS A REAL 23,044-BYTE FUNCTION - worker B's
     305-byte jump-table model is REFUTED by on-disk evidence.**
     `.pdata` (pefile parse, e39_pdata.py): entry
     0x1403f1fa0-0x1403f79a4 = 23044 B; the next .pdata entry is
     0x1403f79b0 (84 B) - there is no 305 B function at this address.
     Objdump head (e39_3f1fa0_head.txt): full x64 prologue
     (`mov %rsp,%rax; mov %rbx,0x10(%rax); push %rbp/%rsi/%rdi/%r12-%r15;
     lea -0x668(%rax),%rbp; sub $0x730,%rsp`, xmm6-xmm15 spills
     @0x1403f1fc0-2001), stack-cookie store `mov %rax,0x580(%rbp)`
     @0x1403f200c, and 11 stacked-argument loads
     [rbp+0x690..0x700] @0x1403f201d-83 (13+ args - consistent with a
     large virtual, not a 5-arg jump table). Vtable qword parse
     (pefile, e39_out.txt): water vt `0x140b148b0` slot107 @0x140b14c08
     = `0x1403f1fa0` (B's slot ID 107 / "virtual_856" = 107*8 is
     CORRECT; slot120 = `0x1403f16d0`). Worker B's "305 B assembly-only,
     jump-table dispatch over R9, no callees" (PROGRESS-B 15:0x entries,
     analyze_function result) describes B's Ghidra checkpoint
     fragmentation, not the binary: Ghidra split this function at
     try-blocks / unusual control flow and reported the first fragment.
     Contrast: the same .pdata parse gives 0x14049f440 = 3172 B and
     0x140314470 = 89 B head + fragments, matching s35 - the method is
     sound where it matters. Per FOCUS, per-body decode of this water
     slot belongs to B; E records only the size refutation + the
     heightfield caller verification below. A human/B should correct
     checkpoint-B's model for 0x1403f1fa0 (the "not a per-frame hotspot"
     dismissal in B's entry does not follow from a 305 B fragment).

  2. **The five heightfield sites inside 0x1403f1fa0 are REAL and
     gated (E-lane caller verification, s34/s35 attribution stands).**
     - `terrain_point_surface_sample` (0x140314470) x3 @0x1403f25ec /
       0x1403f447a / 0x1403f6611 (fresh objdump e39_ctx_*; full-text E8
       census agrees). First site detail: out-default 1.0f stored
       @[rsp+0x60] (`movl $0x3f800000` @0x1403f258e) before the call;
       cached-arg = [r14+0x4b0] @0x1403f25a9-b0 (r14 = rcx mgr arg,
       saved @0x1403f201a); point ptrs [rbp+0x20]/[rbp+0xa8]/
       [rbp+0x220] -> stack slots; r8=[rbp+0xc8]... (rdx=[rbp+0xc8],
       r8=[rbp+0x98], r9=[rbp-0x10]). Post-sample gate
       `cmpl $0xf,[def+0xecc]` @0x1403f25fe + `cmp %r15,0x4b0(%r14)`
       @0x1403f260b (jne skip) - a definition-type check after sampling.
     - `terrain_heightfield_add` (0x140312ca0) x2 @0x1403f279f /
       0x1403f66d3 (e28_fulltext census re-grepped this session: 7
       add sites image-wide = these 2 + 48f799/f7c4/f82c +
       49ff75 + 7943c6). Both gated on a computed delta != 0 before
       the call (`ucomiss %xmm10,%xmm2` @0x1403f2776 /
       `ucomiss %xmm8,%xmm2` @0x1403f66ab; delta = [rbp+0x280] /
       [rbp+0x1e0]); tag r9d = [rbp+0x6d0] (a stacked arg - caller
       supplied, not a constant); first site rcx = [rbp-0x10]
       (stacked-arg ptr), second rcx = rbx (own arg2 saved
       @0x1403f2013-16). Both sites freshly preceded by the same
       helper pair: `0x1402eec20(rcx=r14+0x148, ...)` @0x1403f2750 /
       @0x1403f668e + `0x1402ed500` @0x1403f26ce/4486/6640 (generic
       matrix helpers; undecoded, no E rename). Globals used:
       0x140bb3f50 = 0x3dcccccd (0.1f) @0x1403f25f5, 0x140bb3ff0 =
       0x3e4ccccd (0.2f) @0x1403f2711 (pefile-decoded s39).
     - No gate bug claimed: both adds are delta-gated, the sample's
       type gate is a plain equality test, and the adds' tags come
       from the caller's stacked args (upstream semantics = B/water
       lane). No patch proposed.

  3. **Attribution corrections recorded (SYMBOLS-E s39, last line
     wins):** (a) the s35 caller lists for 0x140314470 (3 sites) and
     0x140312ca0 (2 sites) saying "fn 0x1403f1fa0" are CORRECT as
     written - the containing function is the real 23 KB slot107 body,
     not a stub; s34/s35's "23 KB fn" phrasing stands. (b) B's
     PROGRESS claim "r2's 22,796-byte size was inflated by try-blocks;
     Ghidra reports 305 bytes" is backwards: r2/pdata 23,044 B is the
     true range; the 305 B figure is the Ghidra fragment. Handoff to B
     (do not re-litigate statically; B can re-derive in checkpoint-B):
     0x1403f1fa0 .pdata span + prologue above. E takes no position on
     B's checkpoint name beyond slot identity (`virtual_856` = slot107,
     retained in SYMBOLS-E s39 line).

- Proposed fixes: none applied (read-only). No new patch proposed.
  Standing proposals unchanged: s13 sea-floor copy, s17-20 dims clamp,
  s24/s25 list0 alloc count 4 (all pending human review). The s37
  gy-fix (b) remains withdrawn (s38).

- Exact next steps for the following session:
  1. PARKED (do not re-census, needs Ghidra/dynamic worker): host+0x12200
     drain, body+0x238 consumer, entry+0x178 reader. hf+0xc8 CLOSED
     incl. gy (s37/s38) - do not re-open.
  2. G/A handoff outstanding (s30/s33/s34): vt 0x140baf030 RTTI name,
     G's cef64f note, 3919b0 flag off-by-one (E settled s33). Await G.
     New s39 note for B: 0x1403f1fa0 is a 23,044 B slot107 body
     (pdata + prologue evidence in SYMBOLS-E s39); checkpoint-B's
     305 B/jump-table model should be re-derived there. No E action
     until B responds.
  3. Still open: 49bb80 containers (B lane); definition+0x58 (B);
     sea-floor fix (s13) coordination with G; dims clamp (s17-20) and
     list0 alloc (s24/25) pending human review; editor flag byte
     [[editor+0xe38]] writers (B lane, s32). Restore PROGRESS-E
     sessions 1-12 if transcripts surface; keep appending (do not
     overwrite).

## 2026-12-09 15:36 UTC (session 40)

- What I looked at this session: FOCUS.md, ../GOAL.md, PROGRESS-E sessions
  13-39 (full arc re-read), SYMBOLS-E/TYPES-E tails, CONFLICTS.md (E rows:
  0x1408caf70 vs J, cef64f settled, vt_* vs G - no E action this session),
  REJECTED.txt (B:21/B:174/E:383/K:92; E:383 = 0x140790f26 already fixed s29),
  PROGRESS-B tail (15:44/16:25: rings A/B = tick+0x98/+0x110 grower
  0x140489520 pow2 caps - B lane, no overlap with this session's target).
  Took the stale s9/s11 note "body+0x528 consumer (mesh rebuild) unfound"
  (still in SYMBOLS-E line for 0x1404a5410) as the session target: recover
  the full lifecycle of the clean/damaged voxel-box rings (body+0x510 /
  body+0x528, 24B records) - who reads them, when, and what happens on
  build failure. No Ghidra/REA per FOCUS; objdump + python/pefile
  (.pdata bounds, E8 caller census over e28_fulltext.txt, disp32-modulo
  census with correct .pdata fragment mapping) only. New scratch in
  /root/stormworks-re/worker-E/: e40_51d0_5410.txt (fresh full dump
  0x1404a51d0-0x1404a5650), e40_8bd120.txt, e40_4a5830.txt,
  e40_4a5a10_head.txt, e40_4a8c00_head.txt, e40_491090.txt (excluded
  false positive), e40_4a03a4.txt (excluded false positive),
  e40_48b120caller.txt, e40_scan.py (failed header map, kept for audit),
  e40_scan2.py/e40_scan2_out.txt (545 disp hits). Binary SHA-256
  re-verified d854d69835917fc538e1a47216679729d26550ac96f94fead69109d8480c86e0.
  SYMBOLS-E/TYPES-E session-40 blocks appended (last line wins).

- Concrete findings:

  1. **+0x528/+0x510 CONSUMER RESOLVED: there is none - the rings are
     write-only registries with IMMEDIATE build+install inside the twin
     register fns (supersedes s9/s11 "consumer unfound").** Fresh dump
     e40_51d0_5410.txt, damaged twin `vehicle_body_register_damaged_voxel
     0x1404a5410` (563B to ret @0x1404a5642):
     - (a) Dedup probe: size@[body+0x538] @0x1404a543c; if nonzero,
       linear scan (div by cap@[+0x530] @0x1404a5465, triple cmp
       [elem+0/+4/+8] @0x1404a5470/78/81). Hit -> jump straight to the
       build @0x1404a552f with r9 = existing record (test r9!=0
       @0x1404a5493-96; note buckets ptr null would fall through to
       append - defensive dead branch, buckets non-null when size>0).
     - (b) Miss -> append {min=int3, max=min+16 int3} (grow 0x1408e1930
       @0x1404a54c1 when size==cap, newcap=max(2cap,0x20); stores
       movsd @+0, z @+8, {x+16,y+16} @+0xc @0x1404a551c, z+16 @+0x14),
       ebx = size-1 (record index for rollback).
     - (c) IMMEDIATELY builds: zeroed 0x40 local out @rbp-0x40, call
       `build_damaged_cell_extracts 0x1404a5a10(body, rec_r9, &local)`
       @0x1404a5556. Gates: out count@[rbp-0x20]==0 -> rollback
       (@0x1404a555b je 0x1404a55f5); first 0x90 elem's [+0x10]==0 ->
       rollback (@0x1404a5578 je). Else installs into damaged cells at
       body+0x588: `473800(&body+0x588, triple)` @0x1404a5589 ->
       `473740(cell, arg2)` @0x1404a5597 -> per-elem loop
       `4736b0(cell)` + `473410(cell, arg2, elem)` @0x1404a55d5/e3
       gated per elem on [elem+0x58]!=0 && [elem+0x10]!=0
       (@0x1404a55c6/cc). Rollback: remove box from +0x528 via
       `0x1408bd120` @0x1404a55fa + remove cell via
       `0x140473910(&body+0x588, arg2, triple)` @0x1404a560c, then
       free local out containers (0x1408bd3f0 x2 @0x1404a5616/20).
     Clean twin `vehicle_body_register_clean_voxel 0x1404a51d0` is
     instruction-identical against body+0x510 (size@+0x520) ->
     `0x1404a6d70` @0x1404a5320 (flag r9b homed @0x1404a51df, reloaded
     movzbl [rbp+0x48] @0x1404a5311; note 5410 takes NO flag arg -
     damaged build is unflagged) -> cells body+0x540, rollback
     @0x1404a53ba/cc. So the "consumer" is the register fn itself:
     the ring exists only for dedup + rollback of the just-built cell.
     SYMBOLS-E s9 line ("consumer (mesh rebuild) unfound") and TYPES-E
     s9 comment are superseded by the s40 correction blocks.

  2. **Caller census corrected (full-text E8 scan, e40).**
     - 0x1404a5410: 4 E8 callers (s9 said "sole caller 4a2de0 phase4",
       s11 addendum listed 4 total - s40 re-verifies the 4 and pins the
       sites): @0x1404a2d31 (tag-0x35 applier 0x1404a1bf0 tail),
       @0x1404a34d5 (0x1404a2de0 phase4), @0x1404a368c (per-cell loop in
       `0x1404a3590`, after slot81/82 bounds + 0x1404a4ee0 enumerate
       @0x1404a3645 - fresh dump this session), @0x1404a59b3 (tail loop
       in `vehicle_body_register_all_body_voxels_damaged 0x1404a5830`
       @0x1404a59a0-b3: spatial bounds via 0x1408e80a0 @0x1404a58de,
       align-16 triple loop step 16, tail bounds-reset
       0x140473b60(&body+0x540) @0x1404a59e7). So damaged cells are
       (re)built eagerly at damage time and at whole-body register-all
       time; there is no deferred per-tick drain in-lane.
     - 0x1404a51d0: 2 E8 callers @0x1404a5198 (4a50f0 matcher) +
       @0x1404a57d7 (4a5650 register-all-clean) - stands from s11/s32.
     - 0x1408bd120 (remove-at-index): 3 callers = the two rollbacks
       (@0x1404a53ba, @0x1404a55fa) + @0x14048b845 in B's rings-grow fn
       0x140489520 with rcx=rsi @0x14048b842 (a caller-local ring, NOT
       body+0x510/+0x528 - verified e40_48b120caller.txt). Fully decoded
       this session (e40_8bd120.txt): index>=size-1 skips the shift
       (@0x1408bd135-37 unsigned compare); else shift-left (movups 16B
       @0x1408bd161/16a + movsd 8B @0x1408bd16f/176, dual divl cap
       @0x1408bd152/15e); size--; free-if-empty (0x1409b6ac0
       @0x1408bd199 + zero hdr); else shrink-if size<cap/2 (shr
       @0x1408bd1b3) && cap>0x20 via grow 0x1408e1930(cap>>1)
       @0x1408bd1c1. Bounded shift loop (size iterations) - no
       unbounded shape. Rollback callers pass ebx=size-1 (just-appended
       record) on the miss path or the dedup-hit index, both < size,
       so the shift-skip branch is for the last-element case only.

  3. **No other header reader exists (bounded negative, disp census).**
     Full-text scan for disps 0x528/0x530/0x534/0x538 (545 hits
     image-wide; e40_scan2_out.txt, .pdata-fragment attributed):
     in the vehicle-body range the ONLY body-relative users are the
     writer twins (5410's 6 sites), the full-reset clear in
     `0x14049bb80` (@0x14049bc95 cmp cap, @0x14049bc9e free buckets,
     @0x14049bcaa zero buckets/cap - already in s12 dump), the
     clear in `0x1404a8c00` (single lea @0x1404a8c52), the destructor
     clear in `0x1404bce00` (@0x1404bd05a-7c), and the ctor zero in
     `0x14049a390` (@0x14049a662-85 stores 0 to +0x510/+0x518/+0x520/
     +0x528...). Two false positives excluded by inspection:
     `0x140491090` (matrix mulsd on [rcx+0x528/0x530/0x538] doubles -
       a component matrix field, stride differs, e40_491090.txt) and
     `0x1404a03a4` (movss stores to [rax+0x530/0x534] after slot+0x1a0
       call @0x1404a0864 - a component subobject field, e40_4a03a4.txt).
     No function walks the +0x528 ring outside the twins. Do NOT
     re-census +0x528. (The +0x540/+0x588 cell registries ARE read
     elsewhere - render path via 4a9150 install - B lane; E makes no
     claim on them.)

  4. **Perf note (no patch).** The dedup probe is O(size) linear with a
     divl per probe (@0x1404a5465 twin @0x1404a522a) and is re-run on
     every register call, including the per-cell loops in 4a3590 /
     4a5830 (so whole-body register-all is O(cells x ring) = O(n^2) in
     cell count, same shape as the s32 4a4ee0 note - editor/load path,
     not per-frame gameplay). Rollback shift is O(size) but only on
     build failure. No change proposed without counts; flagged for
     profiling if vehicle load with many damaged cells hitches.

- Proposed fixes: none applied (read-only; no patch proposed). The
  s9 "consumer unfound" framing is closed by finding 1 (no code change,
  documentation correction only - SYMBOLS-E/TYPES-E s40 blocks).
  Standing proposals unchanged: s13 sea-floor copy, s17-20 dims clamp,
  s24/s25 list0 alloc count 4 (all pending human review).

- Exact next steps for the following session:
  1. PARKED (do not re-census, needs Ghidra/dynamic worker): host+0x12200
     drain, body+0x238 consumer, entry+0x178 reader. hf+0xc8 CLOSED
     (s37/s38). body+0x510/+0x528 lifecycle CLOSED (s40) - do not reopen.
  2. G/A/B handoffs outstanding (s30/s33/s34/s39): vt 0x140baf030 RTTI
     name, G's cef64f note, 3919b0 flag off-by-one (E settled s33),
     0x1403f1fa0 23KB-body refutation for B (s39). Await responses; no
     E action until then.
  3. Still open: 49bb80 containers beyond the reset/clear fragments
     already decoded (B lane, incl. body+0x650/+0x680/+0xfe0 clears in
     0x14049bb80 - E only if a voxel-damage body surfaces); definition
     +0x58 (B); sea-floor fix (s13) coordination with G; dims clamp
     (s17-20) and list0 alloc (s24/25) pending human review; editor flag
     byte [[editor+0xe38]] writers (B lane, s32). Restore PROGRESS-E
     sessions 1-12 if transcripts surface; keep appending (do not
     overwrite).

## 2026-12-09 15:42 UTC (session 41)

- What I looked at this session: FOCUS.md, ../GOAL.md, PROGRESS-E sessions
  13-40 (full arc re-read), SYMBOLS-E/TYPES-E tails, CONFLICTS.md (E rows:
  0x140391620/16f0/19b0 vs G, 0x1402e4360 vs J, cef64f settled, vt_* vs G --
  no E action), REJECTED.txt (0x140790f26 stale-fixed s29; B ptr_ lines
  already superseded), PROGRESS-B 15:16/15:20 entries (B's Ghidra view:
  0x140394840 indirect-only; 0x1403f1fa0 305B fragment -- s39 refutation
  stands, not re-litigated). Took session-40's open thread: the cell-registry
  install path `vehicle_cell_registry_install_extract 0x140473410` and its
  helpers (0x1408d4830/0x1408d45a0/0x1408f74b0/0x1408f75c0/0x14020ff20),
  the deferred-event geometry registration they feed, and the
  holder-clear asymmetry between install and clear. No Ghidra/REA per
  FOCUS; objdump + python/pefile (.pdata bounds, RTTI COL/TD parse) only.
  New scratch in /root/stormworks-re/worker-E/: e41_473410_full.txt,
  e41_8d4830.txt, e41_8d45a0.txt, e41_8f74b0.txt, e41_8f75c0.txt,
  e41_8f4750.txt, e41_20ff20.txt (head), e41_4736b0.txt (append+clear),
  e41_473aa0.txt (clear-all + bounds-reset head). Binary SHA-256
  re-verified d854d69835917fc538e1a47216679729d26550ac96f94fead69109d8480c86e0.
  SYMBOLS-E/TYPES-E session-41 blocks appended (last line wins).

- Concrete findings:

  1. **473410 INSTALL DECODED (658B, pdata 0x140473410-0x1404736a2; fresh
     dump e41_473410_full.txt).** Args: rcx=mesh_elem_60 (r14), rdx=arg2
     (rsi, saved @0x14047342e), r8=extract_elem_90 (rdi @0x14047342b).
     THREE independent pair blocks, each building ONE stack temp at
     [rbp-0x30] (rcx=lea -0x30 @0x14047345c/526/5e8), temp layout
     {verts_buf@+0x00, verts_bytecap@+0x08, idx_buf@+0x10,
     idx_bytecap@+0x18, vert_count@+0x20, idx_count@+0x24} (0x28B, proven
     from 0x1408d4830 below):
     - pair0 HARD GATE: [extract+0x58]==0 @0x140473434 OR
       [extract+0x10]==0 @0x14047343f -> exit @0x140473686. ensure
       0x14020ff20(arg2, mesh_elem+0x30) @0x140473450; temp-init
       0x1408d4830(rcx=&temp, edx=[extract+0x10] verts0 size,
       r8d=[extract+0x58] idx0 size) @0x140473460; memcpy verts: slot =
       `[extract+0x0c] divl [extract+0x08]` @0x140473467-46b, src =
       buckets0+(slot*0x1c) @0x140473471/477-47b, n = size*0x1c, dst =
       temp+0x00 ([rbp-0x30]) @0x14047347e-482; memcpy idx: slot div by
       [extract+0x50], src = idx0_buckets + slot*2 @0x140473489-49a,
       n = 2*idx_size, dst = [rbp-0x20]; bounds 0x1408d45a0(rcx=&temp,
       rdx=mesh_elem+0x30) @0x1404734af; register 0x1408f74b0(arg2,
       mesh_elem, &temp) @0x1404734be; temp free (idx iff [-0x18]!=0
       @0x1404734c4-d6; verts iff [-0x28]!=0 @0x1404734e3-f2).
     - pair1: gates [extract+0x70]==0 @0x1404734ff OR [extract+0x28]==0
       @0x140473509 -> skip to @0x1404735bb. Same shape with holder
       mesh_elem+0x10 (ensure @0x14047351a, temp-init verts1@0x28/
       idx1@0x70 @0x14047352a, memcpy divs @0x140473532/554, register
       @0x14047357d) -- NO bounds call.
     - pair2: gates [extract+0x88]==0 @0x1404735bb OR [extract+0x40]==0
       @0x1404735c8 -> exit. Holder mesh_elem+0x20 (ensure
       @0x1404735d9, temp-init verts2@0x40/idx2@0x88 @0x1404735ec,
       memcpy divs @0x1404735f4/616, register @0x140473648) -- NO bounds
       call.
     Holder offsets (+0x30/+0x10/+0x20) match TYPES-E s40. Install does
     NOT clear the target holder first: ensure-then-overwrite via the
     deferred events. Clearing is 473740's job (finding 4).

  2. **TEMP + BOUNDS + REGISTER helpers decoded.**
     - `temp_mesh_buffer_init_sizes 0x1408d4830` (178B,
       e41_8d4830.txt): zeroes temp {+0 buf0, +8 cap0, +0x10 buf1,
       +0x18 cap1} @0x1408d4851-5e; stores vert_count@+0x20,
       idx_count@+0x24 @0x1408d485e-61; buf0 need=count*0x1c (imul
       @0x1408d4865): if cap!=need free old [rcx] (cmp/test @0x1408d4868-
       75) + zero, alloc via 0x1409b6adc(edx=0x10) @0x1408d488b, store
       buf@+0/cap@+8; buf1 need=2*count (lea (esi,esi) @0x1408d4896)
       same pattern into +0x10/+0x18.
     - `temp_mesh_expand_bounds_doubles 0x1408d45a0` (head to
       @0x1408d4677 ret, past the 8B pdata fragment; e41_8d45a0.txt):
       writes sentinels 0x7fefffffffffffff (+DBL_MAX-class) at
       bounds+0/+8/+0x10 and 0xffefffffffffffff at +0x18/+0x20/+0x28
       @0x1408d45aa-5cd; if [temp+0x20] vert_count==0 returns; else loop
       r8d<count reading f32 pos @vert+0/+4/+8 (0x1c stride from
       [temp+0] @0x1408d45ef-f3), cvtps2pd, minsd into lo
       @0x1408d45f6-627, maxsd into hi @0x1408d462c-668. PAIR0 ONLY
       (pair1/pair2 holders keep prior bytes past +0x08).
     - `resource_manager_register_temp_mesh 0x1408f74b0` (258B,
       e41_8f74b0.txt): if [holder+0]==0 ret @0x1408f74cb-cf. EV-A:
       alloc 0x28 (0x14095ca68 @0x1408f74da), vt head 0x140bb02b0 then
       0x140b6abe8 (COL 0x140bc9f30 TD
       ".?AUevent_update_object_geometry_vertex@
       c_resource_manager_deferred@@"), payload {+8=[holder+0],
       +0x10/+0x18=0, +0x20=temp vert_count, +0x24=0x1c stride}; swap
       temp verts buf/cap into event @0x1408f751c-35; push via
       0x1408f4750 @0x1408f753e. EV-B: alloc 0x28 @0x1408f7543, vt
       0x140bb02b0/0x140b6e558 (COL 0x140bed070 TD
       ".?AUevent_update_object_geometry_index@
       c_resource_manager_deferred@@"), payload {+8=[holder+0],
       +0x20=idx_count}; swap idx buf/cap @0x1408f757a-91; push
       @0x1408f759a. Buffers TRANSFERRED by swap (no copy) -- the
       caller's post-register free runs only if a buffer remained
       non-empty.
     - `deferred_event_ring_append_ptr 0x1408f4750` (95B,
       e41_8f4750.txt): generic ptr-ring push on mgr {buckets@+0
       cap@+8 off@+0xc size@+0x10}: grow 0x1408e2260(max(2cap,0x20))
       @0x1408f476c-7d when full; slot=(off-1+newsize)%cap div
       @0x1408f4789-97; store [ring+slot*8]=ptr @0x1408f479d.

  3. **ENSURE + CLEAR helpers decoded; holder-null guard = no events.**
     - `ensure_cell_mesh_holder 0x14020ff20` (207B, e41_20ff20.txt
       head): if [holder+0]!=0 ret @0x14020ff35-39. Else
       [holder+8]=mgr @0x14020ff3f; alloc 0x10, vt 0x140b62cf8 then
       0x140b772e8 (COL 0x140bf1500 TD
       ".?AUc_resource_object_geometry@@"), +8=0; [holder+0]=it
       @0x14020ff6e. Then alloc 0x10, vt 0x140bb02b0/0x140b68cf8
       (COL 0x140bd25b0 TD
       ".?AUevent_create_object_geometry@
       c_resource_manager_deferred@@"), +8=geometry; append to mgr
       ptr ring (grow 0x1408e2260 @0x14020ffbb, div slot
       @0x14020ffd5, store [ring+slot*8] @0x14020ffdb). Called with
       holder=mesh_elem+0x30/+0x10/+0x20 from 473410 (@0x14047344a/
       513/5d2). Deferred-event APPLICATION is renderer lane (B);
       E records the enqueue side only.
     - `resource_manager_unregister_holder 0x1408f75c0` (95B,
       e41_8f75c0.txt): if [holder+0]==0 ret @0x1408f75d0-d4. Alloc
       0x10, vt 0x140bb02b0 then 0x140b83b98 (COL 0x140bc9160 TD
       ".?AUevent_destroy_object@c_resource_manager_deferred@@"),
       payload +8=[holder+0]; push via 0x1408f4750 @0x1408f7606; then
       [holder+0]=0, [holder+8]=0 @0x1408f760d-10.

  4. **HOLDER-CLEAR ASYMMETRY (semantic, no patch proposed).**
     - `vehicle_cell_registry_append_mesh_elem 0x1404736b0` (133B,
       e41_4736b0.txt): grow 0x1408e5060(max(2cap,0x20)) @0x1404736d6;
       slot div @0x1404736e2-f0; elem=buckets+(slot*3<<5) @0x1404736f3-fb;
       zero 0x60 bytes (12 qword stores @+0x00..+0x58 step 8
       @0x140473700-72b). All four holders zeroed on append.
     - `vehicle_cell_registry_clear_cell_meshes 0x140473740` (body past
       the 8B pdata fragment; e41_4736b0.txt @0x140473740-7f0): per
       0x60 elem (divl @0x14047377e) calls 0x1408f75c0(arg2, elem+0x00)
       @0x14047378f, (arg2, elem+0x10) @0x14047379b, (arg2, elem+0x20)
       @0x1404737a7 -- THREE holders, NOT +0x30. Then frees cell
       buckets if cap!=0 @0x1404737c4-cd + zeroes hdr, or zeroes off
       @0x1404737e5 if cap==0.
     - `vehicle_cell_registry_clear_all_cells 0x140473aa0` (186B,
       e41_473aa0.txt): per 0x58 cell call 473740 @0x140473adb; second
       loop: if [cell+0x08]!=0 free buckets [cell+0] via 0x1409b6ac0
       @0x140473b08-b11 + zero @+0/+8; zero qword @cell+0xc
       @0x140473b1d. Then free container buckets if cap!=0
       @0x140473b28-31 + zeroes, or zero off @0x140473b43. The second
       loop frees the cell's first-sub-container buckets directly (no
       destroy event -- 473740 already nulled elem+0x00's ptr via
       8f75c0, so no event is owed for it).
     - Asymmetry: pair0's holder (+0x30) is written by 473410
       (ensure+bounds+register) but never cleared by 473740/473aa0
       (which clear +0x00/+0x10/+0x20). Pair1/pair2 holders are created
       by 473410 and destroyed by 473740. The +0x00 holder is cleared
       by 473740 but never written by 473410 (its slot stays null
       after append, so 8f75c0's [holder+0]==0 guard makes it a no-op
       on the normal path). Whether +0x30's bounds block
       ([elem+0x30..0x58], written over the holder by 8d45a0) is ever
       stale after a reinstall is a renderer-lane question (B); no
       bug claimed. Recorded so the next session does not "fix" the
       fourth clear call blindly.

  5. **Perf note (no patch).** `resolve_containing_procedure` for
     0x140473410: install copies the full vert/index arrays per pair
     (memcpy via 0x1409a1120 in 473410) into a fresh temp, then SWAPS
     the temp buffers into deferred events (8f74b0) -- one extra
     full-mesh copy per pair per register call, on top of the
     builder's own emit. On whole-body register-all (4a5830/4a9150)
     this is per-cell; flagged for profiling if vehicle load hitches
     correlate with mesh size. No change proposed without counts
     (the copy avoids mutating the extract ring in place).

- Proposed fixes: none applied (read-only; no patch proposed). The
  holder-clear asymmetry (finding 4) is reported for a human/B-lane
  judgement; adding a fourth 8f75c0 call for +0x30 in 473740 is a
  one-call change but would change destroy-event traffic for pair0
  holders and MUST NOT be drafted without confirming the renderer
  expects pair0's geometry object to survive cell clears (it is the
  pair0 hard-gate holder; its bounds block at +0x30..0x58 is also
  rewritten only by 8d45a0). Standing proposals unchanged: s13
  sea-floor copy, s17-20 dims clamp, s24/s25 list0 alloc count 4
  (all pending human review).

- Exact next steps for the following session:
  1. PARKED (do not re-census, needs Ghidra/dynamic worker): host+0x12200
     drain, body+0x238 consumer, entry+0x178 reader. hf+0xc8 CLOSED
     (s37/s38). body+0x510/+0x528 lifecycle CLOSED (s40). Cell install
     path CLOSED (s41) incl. holder-clear asymmetry -- do not re-open
     without a B-lane renderer question.
  2. G/A/B handoffs outstanding (s30/s33/s34/s39): vt 0x140baf030 RTTI
     name, G's cef64f note, 3919b0 flag off-by-one (E settled s33),
     0x1403f1fa0 23KB-body refutation for B (s39). New s41 note for B:
     deferred-event enqueue side decoded (8f4750/8f74b0/8f75c0/20ff20);
     event APPLICATION (who drains the mgr ring and uploads to D3D)
     is B/render lane. Await responses; no E action until then.
  3. Still open: 49bb80 containers beyond the reset/clear fragments
     already decoded (B lane, incl. body+0x650/+0x680/+0xfe0 clears in
     0x14049bb80 -- E only if a voxel-damage body surfaces); definition
     +0x58 (B); sea-floor fix (s13) coordination with G; dims clamp
     (s17-20) and list0 alloc (s24/25) pending human review; editor flag
     byte [[editor+0xe38]] writers (B lane, s32). Restore PROGRESS-E
     sessions 1-12 if transcripts surface; keep appending (do not
     overwrite).

## 2026-12-09 15:40 UTC (session 42)

- What I looked at this session: FOCUS.md, ../GOAL.md, PROGRESS-E sessions
  13-41 (full arc re-read), SYMBOLS-E/TYPES-E tails, CONFLICTS.md (E rows
  unchanged), REJECTED.txt (0x140790f26 stale-fixed s29). Took the s35
  thread: "the expensive scatter (69x 0x140577bc0) is in the caller
  57da40, not here" -- decoded the scatter + holder-create chain called
  by `build_tile_placement_table 0x14057da40`. No Ghidra/REA per FOCUS;
  objdump + python/pefile (.pdata bounds, rip-relative string/float
  decode, full-text E8 census over e28_fulltext.txt) only. New scratch in
  /root/stormworks-re/worker-E/: e42_577bc0_full.txt (0x140577bc0-0x140577ed0),
  e42_577770.txt (0x140577770-0x140577e00 inc. 577860 body), e42_8e2770.txt,
  e42_8b9790.txt, e42_57da40_head.txt. Binary SHA-256 re-verified
  d854d69835917fc538e1a47216679729d26550ac96f94fead69109d8480c86e0.
  SYMBOLS-E/TYPES-E session-42 blocks appended (last line wins; incl.
  corrections to the s1 scatter sketch).

- Concrete findings:

  1. **SCATTER `0x140577bc0` FULLY DECODED; s1 probe senses CORRECTED.**
     `tile_placement_scatter_find_spot` (773B+, e42_577bc0_full.txt):
     state = caller dword ptr (arg4 r9 saved, [rbp+0xcf]); seeded once
     by caller. Per attempt @0x140577c20: MSVC LCG
     `state = state*0x343fd + 0x269ec3`, `rand = (state>>16)&0x7fff`,
     FOUR draws per attempt (two consumed even when the range is empty:
     draws @0x140577c2d/60/8c/a9 then the bit-16 draw @0x140577cb4).
     Candidate offsets: dx from `rand1 % (bound+1)` (idiv @0x140577c52)
     with negative-range cmovl to esi @0x140577c5b, then dy from
     `rand2 % ((bound-dx_offset)+1)` (@0x140577c82) + hi; bit 16 of the
     4th rand negates dy @0x140577cbc-c2. Guards: bound arg
     eax=[rbp+0xaf] (int16-range) <= 0 skips BOTH random draws
     (`test eax,eax; jle 0x140577cc4` @0x140577c25-27): candidate =
     origin + defaults, no div-by-(bound+1) with bound 0 (bound+1==1
     would also be safe, but the skip exists). Radius/origin args:
     esi=[rbp+0xa7], [rbp+0xdb] centre-x, rbx=[rbp+0xd7] base-x,
     r14d=[rbp+0xdf] radius (probe-2 gate).
     - Probe 1 (occupied?): octree lookup 0x1408e2770
       @0x140577d1d (rcx=table r13, rdx=&candidate [-39], r8=table+8
       tree, r9=&quadkey [-31], [rsp+0x20]=0x80 half-size). ACCEPTED
       only if NULL (`test rax,rax; jne retry` @0x140577d22-25). Quadkey
       = sign bits of (esi,edi): `(~x>>31) + ((~y>>31)<<1)` via
       not/shr/lea @0x140577cdf-ed; quadrant cell = tree+(key*8)
       @0x140577cf0; -128 (0xffffff80) when coord < 0
       @0x140577cf8/f03 (cmovs). The s1 SYMBOLS-E line said "rejects if
       0x1408e2770 returns nonzero" -- that part is RIGHT (nonzero=occ-
       upied=retry); corrected wording appended s42.
     - Probe 2 (overlap?): `0x1408b9790` @0x140577d66
       (rcx=table, rdx=outbuf [-19], r8=&lo [-21], r9=&hi [-29], built
       as candidate +/- radius @0x140577d3d-54). ACCEPTED only if
       outbuf count dword [-9]==0 (`cmpl $0,-9; jbe accept`
       @0x140577d6b-6f). s1 said "overlap query count>0 rejects" -- also
       right in effect, but the mechanism is a COUNT in a caller stack
       outbuf, not a return value; the outbuf string is freed on retry
       @0x140577d71-79 and on accept @0x140577dd8-e3. Radius==0 skips
       probe 2 entirely (`test r14d; je accept` @0x140577d27-2a).
     - Retry bound: `inc r15d; cmp $0x3e8,r15d; jb retry`
       @0x140577d97-9a = 1000 attempts MAX (s1 correct). On exhaustion:
       `movq $0,(%r12)` @0x140577dc0 (out_pair = 0), frees name string
       [rbx] @0x140577e92-9f, returns r12 (= arg2 out ptr, NOT a holder).
     - Success: origin = {[table+0x30]+esi, [table+0x34]+edi}
       @0x140577e00-0a pushed as pair stack args, calls wrapper
       0x140577770 @0x140577e85, THEN `*out_pair = candidate qword`
       @0x140577e8a-8e, frees name string, returns r12. CALLER CONTRACT:
       test *out_pair (0 = scatter failed), not the return value.
       The 69 E8 sites in 57da40 (census s42, all inside 57da40; 23 in
       the head dump alone) follow the pattern rcx=lea table+0x40 or
       stack local table, rdx=&pair local (-8/0x20/0x1c8/0x340...),
       r8/r9 = template args, [rsp+0x20] = arg stack -- and read the
       pair back from the local. No other caller of 577bc0 exists.

  2. **OCTREE PROBES DECODED (both bounded negatives resolved).**
     - `tile_grid_octree_point_lookup 0x1408e2770` (211B recursive,
       e42_8e2770.txt): node = [root]; NULL -> NULL @0x1408e2786.
       Depth arg [rsp+0x70]==1 -> return [node] payload @0x1408e2795.
       Else mid = ((pair - quadkey)>>1) arithmetic @0x1408e27a8-b5;
       child offset = 0x10 if pair.y+mid >= node.y else 0
       (cmovge @0x1408e27dd-e1), 0x8 if pair.x+mid >= node.x
       @0x1408e27e4-ec; descend node+off with clamped search box
       {max/min of (pair, mid)} @0x1408e27fd-811, recurse @0x1408e2811.
       NULL = free cell, non-NULL = occupied leaf payload. The 57da40
       quad-insert path uses the SAME probe with the INVERTED gate
       (`test rax; je skip` @0x14057e121-129: insert only into free
       cells) -- consistent semantics, different consumer.
     - `tile_grid_overlap_query 0x1408b9790` (337B, e42_8b9790.txt):
       early-out with count 0 when lo < -128 or hi >= 128
       @0x1408b97b9-e3. Else 2x2 walk over table+8 cells: ebx step
       0x100 / edi step 2 @0x1408b986a-73, cell key = (esi>>1)-128
       @0x1408b981c-1e and (ebx>>1)-128 @0x1408b983a-3f; per cell calls
       0x1408e2570 (append-matches helper, NOT decoded -- outbuf sink
       [rsp+0x20], cellkey sink [rsp+0x28], lo r8 / hi r9 forwarded)
       @0x1408b9865. Scatter reads ONLY the count; entries discarded.

  3. **HOLDER-CREATE WRAPPER `0x140577770` -> BODY `0x140577860` DECODED.**
     Wrapper (235B, e42_577770.txt @0x140577770-85b): (a) name lookup
     `0x140576680` @0x1405777ac with rcx=[rsp+0xc0] container,
     rdx=[rsp+0xf8] name-MSVC-string, r8=arg3 -- the lookup returns
     `elem+0x10` (the stored name string ptr @+0x10) on hit @0x14057670b
     or NULL @0x1405766ec; (b) ~14 stack args shuffled verbatim
     ([rsp+0x78] byte from [rsp+0x100] @0x1405777b1-bd, [rsp+0x60] from
     [rsp+0xf0] @0x1405777cd-dc, [rsp+0x58] from [rsp+0xe8], qwords
     [rsp+0xe0/d8/d0/c8/b8/b0] -> [rsp+0x50/48/40/38/28/20]) then
     `call 0x140577860` @0x140577839; epilogue restores callee-saved
     regs from the wrapper frame @0x140577846-85b (rax = holder kept).
     Body 0x140577860 (599B, same dump @0x140577860-bb6):
     - Gate: name ptr rdi=[rbp+0xbf]==0 -> return NULL @0x1405778a0-a1
       (no holder). NOTE wrapper does NOT null-check the lookup result
       before forwarding; body gates it.
     - Holder shell `0x140579670` @0x1405778ba (rcx=table, edx=[rbp+a7]
       gx, r8d=[rbp+af] gy): alloc 0xe8 (0x14095ca68 @0x14057968f),
       ctor `tile_holder_state_construct 0x140572260` @0x1405796a6,
       gx-=[table+0x34], gy-=[table+0x30] @0x1405796ae/b1 (origin
       relative - matches scatter's [table+0x30/34]+candidate add).
     - Name copy: len = [src+0xc] @0x1405778c9, alloc via 0x14017ca10
       @0x1405778d4, memcpy len+1 into [holder+0xd8] @0x1405778f1,
       len store [holder+0xe0] @0x1405778fa.
     - Scalar path: `tile_definition_copy_scalars_to_state 0x140572640`
       @0x14057795f (holder, name, defsrc=[rbp+57], ...) then
       `0x1405723a0` @0x14057796a -- SO THE CREATE PATH DOES COPY
       sea_floor_height into holder+0xc4 (cf. s13: only the ACTIVATION
       path 57abf0 skips it). Corroborates s13 scope.
     - Instance naming: backward scan for '.' (strrchr-like 0x1409a5050,
       rdx=0x140ae1f54="." string verified @0x140577996) trims the
       extension @0x140577990-a7; stem/instance strings built with
       "%u" (0x140b915f8 @0x140577a2a) and "_" (0x140ae3270
       @0x140577acc) via 0x14017b550/0x14017ca10/memcpy chains
       @0x1405779c3-a35; registered via `0x140577ed0` @0x140577aec.
       Then: `0x1408d4490([rbp+4f]+0x88)` sink @0x140577b23 writes the
       island height-point triple {gx*4.0f (global 0x140bb4908=4.0f,
       pefile-verified) @+8, gy*4.0f @+0xc, [holder+0xc4] sea_floor
       @+0x10} @0x140577b3b-74 when [holder+0xbc]!=0 -- READS +0xc4 on
       the create path. Purchasable gate: [holder+0xcc]!=0 &&
       0x140296940()->[+9]!=0 -> [holder+0xcd]=1 @0x140577b7c-93.

  4. **NAME LOOKUP `0x140576680` DECODED (linear).** Container
     {cap@+8, off@+0xc, size@+0x10} ptr ring: slot=(off+idx)%cap via
     div @0x1405766c6, ptr=[buckets+slot*8] @0x1405766c8; match needs
     [elem+8]==[query+8] (len) @0x1405766cf-d2 AND strcmp==0
     (0x1409a1850 @0x1405766dd-e4); hit returns elem+0x10 @0x14057670b,
     miss NULL @0x1405766ec. Twin 0x140576720 identical (second caller
     family). Perf: O(n) per lookup; wrapper runs once per placed
     tile at world load (n = template count ~59+, negligible).

  5. **Perf note (no patch).** Worst case scatter cost: 69 sites x up
     to 1000 attempts x (1 octree probe + 4 overlap cell probes via
     0x1408e2570) = ~345k probe calls at world load, each probe O(depth)
     or O(cell entries). In practice the first candidate usually
     succeeds (empty grid), so load cost is ~69 probes. The 1000-attempt
     bound has no backoff -- a densely packed template set retries the
     full LCG+2-probe sequence 1000x per failing tile. Flagged for
     profiling if world load hitches; no change proposed without counts.
     No bug claimed: both probes are read-only, the failure path zeroes
     the out pair, and the wrapper's NULL-name gate is handled in-body.

- Proposed fixes: none applied (read-only; no patch proposed). The s13
  sea-floor copy remains the only E-lane byte proposal in this area; s42
  finding 3 corroborates its scope (create path copies +0xc4 via 572640
  @0x14057795f and reads it @0x140577b6d; activation path 57abf0 does
  neither). Standing proposals unchanged: s13 sea-floor copy, s17-20 dims
  clamp, s24/s25 list0 alloc count 4 (all pending human review).

- Exact next steps for the following session:
  1. PARKED (do not re-census, needs Ghidra/dynamic worker): host+0x12200
     drain, body+0x238 consumer, entry+0x178 reader. hf+0xc8 CLOSED
     (s37/s38). body+0x510/+0x528 lifecycle CLOSED (s40). Cell install
     path CLOSED (s41). Tile scatter/create chain CLOSED (s42).
  2. G/A/B handoffs outstanding (s30/s33/s34/s39/s41): vt 0x140baf030 RTTI
     name, G's cef64f note, 3919b0 flag off-by-one (E settled s33),
     0x1403f1fa0 23KB-body refutation for B (s39), deferred-event
     application for B (s41). Await responses; no E action until then.
  3. Still open: 49bb80 containers beyond decoded reset/clear fragments
     (B lane); definition+0x58 (B); sea-floor fix (s13) coordination
     with G; dims clamp (s17-20) and list0 alloc (s24/25) pending human
     review; editor flag byte [[editor+0xe38]] writers (B lane, s32);
     overlap-append helper 0x1408e2570 body (s42 probe 2 sink -- only if
     a voxel-damage consumer surfaces). Restore PROGRESS-E sessions 1-12
     if transcripts surface; keep appending (do not overwrite).

## 2026-12-09 15:44 UTC (session 43)

- What I looked at this session: FOCUS.md, ../GOAL.md, PROGRESS-E sessions
  13-42 (full arc re-read), SYMBOLS-E/TYPES-E tails, CONFLICTS.md (E rows
  unchanged), REJECTED.txt (0x140790f26 stale-fixed s29; B ptr_ lines are
  B's). Took session-42 next step 3's only remaining E-lane item with a
  concrete address: the overlap-append helper `0x1408e2570` (probe-2 sink
  under `tile_grid_overlap_query 0x1408b9790`, called from scatter
  0x140577bc0). No Ghidra/REA per FOCUS; objdump + python/pefile
  (.pdata absence check, full-text E8 census over e28_fulltext.txt) only.
  New scratch in /root/stormworks-re/worker-E/: e43_8e2570_full.txt
  (0x1408e2570-0x1408e276c), e43_8e2840_insert.txt (sibling insert
  0x1408e2840 head, for the span-semantics cross-check).
  Binary SHA-256 re-verified
  d854d69835917fc538e1a47216679729d26550ac96f94fead69109d8480c86e0.
  SYMBOLS-E/TYPES-E session-43 blocks appended (last line wins).

- Concrete findings:

  1. **`0x1408e2570` FULLY DECODED: recursive quadtree range-collect.**
     Signature (rcx=table, rdx=out ptr-ring, r8=query_lo pair,
     r9=query_hi pair, [rsp+0x20]=&node_ptr (child slot),
     [rsp+0x28]=&key pair, [rsp+0x30]=span). Entry spills r9/r8/rcx
     to shadow slots, loads key r13=[rsp+0xc8] (stack arg6, = caller's
     stack [rsp+0x28]) and node r10=[*slot] ([rsp+0xc0] = caller's
     [rsp+0x20] = table+8+idx*8). NULL node -> return @0x1408e25a1.
     Range test (signed, per axis): [key] > *[r9] -> return
     (@0x1408e25b8-bb `cmp %eax,(%r9); jl`); [key+4] > [r9+4] -> return
     (@0x1408e25c5-c9); [key]+span >= *[r8] -> return
     (@0x1408e25de-e3 `jge`); [key+4]+span >= [r8+4] -> return
     (@0x1408e25e9-f0 jge). I.e. the node square [key, key+span) must
     STRICTLY overlap the query box (edge-touching = reject).
     Leaf (span==1, @0x1408e2603-264b): payload=[node] pushed onto
     the out ptr-ring (header {buckets@+0 cap@+8 off@+0xc size@+0x10}:
     grow 0x1408e2260(max(2cap,0x20)) when size==cap, slot =
     (off-1+newsize)%cap via `div %r8d`, store [ring+slot*8]=payload
     @0x1408e2647). Internal node (@0x1408e2650+): child_span =
     (span - key.y) sar 1 @0x1408e2658-667 (cltd/sub/sar; key.y is
     the -128/0 quadrant origin, so cs==span/2 for origin 0 and
     cs==span for origin -128); flat 2x2 loop: outer esi=0..1
     (@0x1408e272d `cmp $2`) with eax += ebp per row (@0x1408e2720),
     inner r12=2 iterations (@0x1408e270d `sub $1; jne`) with
     ebx += ebp per col (@0x1408e26f7) and edi += 2 (@0x1408e26fe,
     child index step); child key = {key.x + shr(ebx) + shr(eax),
     key.y + shr(ebx) + rol} recomputed per child
     (@0x1408e26b0-cd: eax=ebx>>1 @0x1408e26b6, ecx=[key]+r14d where
     r14d=eax>>1 @0x1408e269d, [rsp+0x4c]=[key+4]+(ebx>>1));
     slot rcx = node_ptr + edi*8 (@0x1408e26d4 `lea (%r10,%rax,8)`,
     edi = child index 0/2/4/6 across the loops). Recursive call
     @0x1408e26ea with (table, out, lo, hi, &slot, &childkey,
     child_span). No .pdata entry for 0x1408e2570 (fragmented fn;
     next pdata entry past 0x1408e276c is the insert twin).
     Cross-check vs the INSERT twin 0x1408e2840 (e43 dump): identical
     span math at entry (cltd/sub edx/sar @0x1408e28b7-bc: child-span
     = (span - key.y)>>1) and identical lane offsets (0/0x8/0x10 via
     cmovge @0x1408e28e4/ef1) -- so collect and insert use the SAME
     (key, span) convention; the quirks below are shared, not a
     collect-only defect. Leaf payload layout confirmed from insert:
     alloc 8B, [leaf]=payload, [*slot]=leaf, ++[table] counter
     @0x1408e2876-8c.

  2. **Span-semantics anomaly (documented, NO patch drafted).** The
     child span cs=(span-key.y)>>1 is NOT span/2 in general: for a
     top-level quadrant origin key.y=-128 with span=128,
     cs=(128-(-128))>>1=128==span (no shrink); the child keys stay
     {key, key+64} in both axes, so cs recomputes to 128 at every
     level and the recursion NEVER reaches span==1 -- those two
     quadrants (3 of 4 top quadrants; top keys from 8b9790 are
     {(esi>>1)-128, (ebx>>1)-128} with esi,ebx in {0,0x100}, i.e.
     -128 or 0) collect NOTHING, ever. Only the key.y==0, key.x==0
     quadrant halves cleanly (128->64->32->16->8->4->2->1, 7 levels).
     The insert twin has the identical formula, and the point lookup
     0x1408e2770 (s42) descends by its own midpoint test, not by this
     span -- so the observable effect is: overlap_query misses
     holders whose cells live in the three negative-origin quadrants
     unless the query box is large enough that the ANCESTOR range
     test passes at a level where... it cannot: with cs==span the
     node square [key, key+span) at every level is the whole
     256-cell span, which always overlaps any in-bounds query, so
     the walk keeps descending the same 4 children at increasing
     child indices... until what terminates it? Nothing in 8e2570
     bounds depth except the span==1 leaf and the range rejects.
     Re-derivation: child key.y for the (0,1) child is
     key.y + (ebx>>1) with ebx incremented by ebp=span per column --
     for cs==span the y offsets also use ebp (the PARENT span, still
     loaded), so children at level+1 have keys key.y+{0,span} with
     span still 128: the (128-(-64))>>1=96 case... this needs care
     beyond a window dump; the honest statement is: cs does not
     halve when key.y<0, termination relies on the range rejects
     pruning (and on the callers' 2x2 top-level walk bounding the
     entry spans to {0x80,0x100}), NOT on cs->1. DO NOT draft a
     "fix cs=span/2" patch: the insert twin shares the formula and
     the tree is built with it; changing only collect would make
     collect disagree with insert. Flagged for a human/B-lane
     runtime trace (does the scatter ever actually miss an occupied
     negative-quadrant cell and double-place?). Reachability of a
     visible symptom is UNPROVEN; the scatter's probe-1 (8e2770
     point lookup) still catches exact-cell occupancy everywhere,
     so probe-2 misses only widen the accepted footprint -- a
     placement-overlap shape, not a crash. No patch proposed.

  3. **Callers (full-text E8 census s43): 11 sites, all same shape.**
     0x1408b9865 (inside 8b9790, the scatter's probe 2),
     0x1408e26ea (self-recursion), and 9 in the 0x14055xxxx range
     (@0x140559c4e, 0x14055a2ab, 0x14055a65e, 0x14055c780,
     0x14055ccf7, 0x14055d4a0, 0x14055f6b1, 0x14055fbde) plus
     @0x1406a2799. Spot-checked two (e43 dumps): both set up
     [rsp+0x28]=&keypair, [rsp+0x20]=&slot (base+idx*8), span
     0x100/0x80 immediate @[rsp+0x30], key = (v>>1)-128 or -0x100
     per-axis -- identical convention to 8b9790, so the helper is a
     general tile-grid range scan, not scatter-private. The 0x14055*
     family (creatures/scene?) enumerates grid occupants the same
     way; per-caller semantics are other lanes' (no E rename beyond
     the helper).

  4. **Perf note (no patch).** With the cs anomaly (finding 2), the
     negative-origin quadrants walk to the range-reject depth for
     every query: each level fans out x4 with a div-free range test
     but full recursive call overhead per node -- bounded by the
     callers' top-level 2x2 windows and the in-bounds query box, so
     worst case is a few hundred calls per probe, negligible at
     world load next to the 345k-probe shape in s42. No change
     proposed without counts.

- Proposed fixes: none applied (read-only; no patch proposed). The
  cs=(span-key.y)>>1 span anomaly is reported with full evidence
  (finding 2) for a human/B-lane runtime check; a naive span/2 patch
  is explicitly NOT recommended (insert twin shares the formula).
  Standing proposals unchanged: s13 sea-floor copy, s17-20 dims
  clamp, s24/s25 list0 alloc count 4 (all pending human review).

- Exact next steps for the following session:
  1. PARKED (do not re-census, needs Ghidra/dynamic worker): host+0x12200
     drain, body+0x238 consumer, entry+0x178 reader. hf+0xc8 CLOSED
     (s37/s38). body+0x510/+0x528 lifecycle CLOSED (s40). Cell install
     path CLOSED (s41). Tile scatter/create chain CLOSED (s42).
     Overlap scan 8e2570 CLOSED (s43) incl. span anomaly -- do not
     re-open without a runtime trace.
  2. G/A/B handoffs outstanding (s30/s33/s34/s39/s41): vt 0x140baf030 RTTI
     name, G's cef64f note, 3919b0 flag off-by-one (E settled s33),
     0x1403f1fa0 23KB-body refutation for B (s39), deferred-event
     application for B (s41). New s43 note for B: 8e2570/8e2840 share
     the cs=(span-key.y)>>1 form; scatter probe-2 may miss
     negative-quadrant overlaps (finding 2) -- runtime check belongs
     to B/worldgen lane. Await responses; no E action until then.
  3. Still open: 49bb80 containers beyond decoded reset/clear fragments
     (B lane); definition+0x58 (B); sea-floor fix (s13) coordination
     with G; dims clamp (s17-20) and list0 alloc (s24/25) still pending
     human review; editor flag byte [[editor+0xe38]] writers (B lane,
     s32). Restore PROGRESS-E sessions 1-12 if transcripts surface;
     keep appending (do not overwrite).

## 2026-12-09 15:49 UTC (session 44)

- What I looked at this session: FOCUS.md, ../GOAL.md, PROGRESS-E sessions
  13-43 (full arc re-read; FOCUS.md's `PROGRESS-E.md` in-dir path is stale --
  the live file is `/root/stormworks-re/PROGRESS-E.md`, sessions 13-43,
  4047 lines at session start; in-dir sessions 1-12 still missing),
  SYMBOLS-E/REJECTED.txt/CONFLICTS.md tails (E conflicts unchanged; no
  overrides in E lane), TYPES-E tail (e_hash_container head,
  e_quadtree_collect_key @1735). Took session-43's only self-flagged loose
  end: the `cs=(span-key.y)>>1` "span anomaly" (s43 finding 2) -- verified
  at instruction level against fresh dumps. Also closed the insert twin
  `0x1408e2840` (only its head had been dumped in s43) and its sibling
  teardown `0x1408e2950` + public wrappers `0x1408af850`/`0x1408af900`.
  No Ghidra/REA per FOCUS; objdump + python/pefile (.pdata via
  PhysicsWorks/scripts/progress.py parse_pe, full-.text E8 census,
  bounded in-memory simulation) only. Binary parsed cleanly via
  parse_pe (20,787 functions; entry/size checks below against the
  GOAL.md SHA-256 d854d69835917fc538e1a47216679729d26550ac96f94fead69109d8480c86e0
  -- full SHA not recomputed this session, no change).
  New scratch in /root/stormworks-re/worker-E/: e44_8e2570_head.txt
  (0x1408e2570-0x1408e26b0), e44_8e2770_pointlookup.txt
  (0x1408e2770-283b), e44_8e2840_insert_full.txt (0x1408e2840-2950),
  e44_8e2950_full.txt (0x1408e2950-2a68), e44_8e2260_grow.txt,
  e44_8af8e2_insertcaller.txt (0x1408af800-af980),
  e44_scan.py (full-.text E8 census).
  SYMBOLS-E/TYPES-E session-44 blocks appended (last line wins).

- Concrete findings:

  1. **s43 FINDING 2 REFUTED AT INSTRUCTION LEVEL: there is no span
     anomaly. `cs = span>>1` in collect, insert AND point-lookup.**
     Session 43 decoded the span math as `cs=(span-key.y)>>1` from
     `cltd/sub %edx/sar` ("key.y is the -128/0 quadrant origin").
     Re-dump (e44_8e2570_head.txt) proves the operand is NOT key.y:
     ```
     0x1408e2658 mov %ebp,%eax     ; eax = span (ebp loaded @0x1408e25d7
                                    ;   from [rsp+0xd0] = caller [rsp+0x30])
     0x1408e265a cltd              ; edx = sign-extension of eax = 0/-1
     0x1408e2660 sub %edx,%eax     ; eax = span - (0 or -1)
     0x1408e2667 sar %eax          ; eax = (span - sign) >> 1  [arithmetic]
     ```
     `cltd` sign-extends **EAX** (span), never a key field -- edx here
     is 0 for every non-negative span, so `cs=(span)>>1` exactly, and
     for negative spans (unreachable: entry spans are 0x80/0x100) it is
     `(span+1)>>1` (round-toward-zero division by 2, the MSVC signed
     `/2` idiom). The `(span-key.y)` reading additionally contradicts
     the register flow: edx at 0x1408e2660 was last written by `cltd`
     @0x1408e265a, and the key.y load ([r13+4] @0x1408e25c1) is dead by
     then (eax reloaded from ebp @0x1408e2658). Identical idiom in the
     insert twin (`mov %edi,%eax; cltd; sub %edx,%eax; sar` @0x1408e28b7-bc,
     edi=span) and in the point lookup (`mov 0x70(%rsp),%eax; cmp $1;
     cltd; sub %edx,%eax; sar` @0x1408e278c-27b5, stack arg = span).
     Bounded in-memory simulation (e44 session script): under the true
     formula every top quadrant {(-128,-128),(0,0),(-128,0),(0,-128)}
     at span=128 reaches span==1 in exactly 7 levels
     (128->64->32->16->8->4->2->1; 21,845 nodes / 16,384 leaves for a
     fully-populated tree -- the natural 128x128 leaf count). Under the
     s43 formula the (0,0) spine never shrinks (span stays 128) and
     other spines run to span 0 then negative (0,-36,-54,...) -- i.e.
     the s43 formula cannot be what the binary does, since shipped
     code builds/queries this tree at world load. CONSEQUENCES
     (retractions, last-line-wins in SYMBOLS-E/TYPES-E s44):
     (a) s43 PROGRESS finding 2's "collect misses negative-quadrant
     overlaps / never reaches span==1" claim is WRONG -- collect
     descends all four quadrants uniformly and terminates on span==1;
     the s43 note "for B: scatter probe-2 may miss negative-quadrant
     overlaps, runtime check belongs to B" is WITHDRAWN.
     (b) The collect descent loop steps `ebx+=ebp` / `eax+=ebp`
     with ebp=parent span and derives child keys via `(ebx>>1)` /
     `(eax>>1)` @0x1408e26b6/bb -- i.e. child offsets are parent-span/2
     = child span, consistent with cs=span>>1. No mismatch.
     (c) s43 finding 4's perf shape ("negative quadrants walk to the
     range-reject depth for every query") is likewise withdrawn; the
     real cost is the normal bounded quadtree walk (range rejects
     prune, span==1 terminates). No patch was ever proposed for this;
     nothing to withdraw on the fix side.
     Root cause of the s43 misread: `cltd` was read as if it formed
     edx from the key pair; in fact all three siblings use the
     compiler's signed-divide-by-2 sequence on the span register.

  2. **`0x1408e2840` insert twin FULLY DECODED (272B .pdata, entry+size
     verified; e44_8e2840_insert_full.txt).** Signature
     `(rcx=table, rdx=payload, r8=cell_pair, r9=&slot, [rsp+0x28]=&key,
     [rsp+0x30]=span)` -- r9/slot, stack key/span mirror collect's
     (slot,key,span) tail. Entry: edi=span `[rsp+0x88]`; span==1 leaf
     (@0x1408e2871-88c): alloc `lea 1(%rdi)`=8B via 0x14095ca68
     (@0x1408e2879), `[leaf]=r15=payload`, `[*slot]=leaf`,
     `incl (%rbp)` ++[table] counter @0x1408e2889. Internal: node=
     `[*slot]`; NULL -> alloc 0x20B node, zero 32B (two movups
     @0x1408e28a7-ad), `[*slot]=node` @0x1408e28b1. Then
     cs=span>>1 (finding 1); mid={key+cs} per axis
     (`lea (%r11,%rax)` @0x1408e28cb, `lea (%rdi,%rax)` @0x1408e28d2);
     quadrant index: cmp mid vs [r12]=cell.x -> cmovge $8 else 0
     (@0x1408e28db-e4), cmp mid.y vs [r12+4]=cell.y -> cmovge $0x10
     else 0 (@0x1408e28e7-f1); slot = node+idx (`lea (%r14,%rcx)` +
     `add %r9` @0x1408e28f5-f9) -- indices {0,8,0x10,0x18} over the
     32B node, i.e. child pointers at +0/+8/+0x10/+0x18, matching the
     4-slot node from s42/s43. Child key = clamped
     {min(cell.x,mid.x), min(cell.y,mid.y)} (cmovl @0x1408e28fc-2914,
     stored [rsp+0x30/34]), child span stored [rsp+0x28]=esi @0x1408e2915,
     recurse @0x1408e292c. Single-child descent (point insert), no
     fan-out -- the exact dual of collect's 2x2 fan-out, and the reason
     collect/insert agree once cs=span>>1. E8 census (full .text,
     e44_scan.py): 19 callers = self @0x1408e292c + 18 external:
     0x14055ba83, 0x140578935, 0x140578a94, 0x140579748,
     0x14057b16e, 0x14057b424, 0x14058734b, 0x14058748b, 0x1405875e3,
     0x140587741, 0x1405878a1, 0x140587a11, 0x140587c31, 0x140587df2,
     0x140587f84, 0x140588122, 0x140588295, 0x1408af8e2. Enclosing
     (parse_pe): 0x140587xxx cluster sits inside worldgen table
     0x140584a80 (15,714B, s35); 0x140578935 inside 0x140578380
     (2,680B); others inside the tile holder-create family already
     named in SYMBOLS-E (579670/57afc0/57b280). All pass span 0x80
     immediates (spot-checked 0x1408af8e2 below; SYMBOLS-E s35/s42
     lines agree).

  3. **Point lookup `0x1408e2770` re-verified against the corrected
     span (203B; e44).** s42's decode stands, with the span line
     corrected: cs = span>>1 via the same cltd idiom
     (@0x1408e27a8-b5; eax=span from [rsp+0x70]). Descent: NULL node
     -> return 0 @0x1408e2786/282f; span==1 -> return [node]
     @0x1408e2795; else mid={key+cs}, quadrant by cmp/cmovge
     {0,8,0x10} (@0x1408e27d8-ec) on cell vs mid, clamped child key
     (cmovl @0x1408e27fa-280a), tail-recurse @0x1408e2811. All three
     tree walks (collect/lookup/insert) now share one verified span
     rule: `child_span = parent_span>>1`, child keys at
     parent_key + {0,child_span} per axis. The tree is a plain
     4-ary quadtree over [-128,128)^2 cells; no quadrant is special.

  4. **Teardown twin `0x1408e2950` decoded (280B; e44_8e2950_full.txt)
     + public wrappers `0x1408af850` (167B) / `0x1408af900` (126B)
     named.** `0x1408e2950(rcx=table, rdx=&slot_array, r8d=span)`:
     ebp=4 children; per child slot rsi+=8: NULL -> next; span>2 ->
     recurse (r8d>>1) then free child node (mov $0x20,%edx @0x1408e29a3,
     0x14095c65c @0x1408e2a38) and `[*rsi]=0`; span<=2 -> payload=
     `[child]` loaded @0x1408e29ad, then the payload destructor
     sequence: if [payload+0x70]!=0 free ([+0x68] via 0x1409b6ac0
     @0x1408e29c0) and zero +0x68/+0x70; zero +0x74; call
     0x1408b9170(payload+0x50) @0x1408e29d9 (134B, 5 E8 callers
     incl. this one -- generic sub-object clear/ctor helper, NOT
     named this session: semantics of payload+0x50 unknown);
     conditional frees at payload+0x38/+0x40, +0x20/+0x28, +0x2c,
     [+0] (+0x8 zeroed) @0x1408e29df-2a22; destroy payload
     (mov $0x88,%edx; call 0x14095c65c @0x1408e2a26-2e); free leaf
     (mov $8,%edx @0x1408e2a33). I.e. span<=2 cutoff: the bottom two
     levels (span 2 and 1) are destroyed inline without recursing to
     span==1 -- payloads are 0x88B objects holding ptr+len/cap pairs
     at +0x68/+0x70, +0x38/+0x40, +0x20/+0x28 (MSVC-string-shaped),
     freed in size order. Public wrappers (e44_8af8e2 dump):
     0x1408af850(container, payload, &cellpair): lazily allocs the
     32B root node into [container+8] if NULL (alloc @0x1408af875,
     zeroed), quadrant index from cell signs via
     `(~x>>31)*2 + (~y>>31)` @0x1408af88c-a4, root slot = root+idx*8,
     key = {cell.x<0?-128:0, cell.y<0?-128:0}
     (cmovs $0xffffff80 @0x1408af8ac-c3), span=0x80
     (mov $0x80,0x28(%rsp) @0x1408af8c7), calls insert
     @0x1408af8e2. 0x1408af900(container): if [container+8]!=0,
     calls teardown 0x1408e2950(r8d=0x80) @0x1408af944, frees the
     root (mov $0x20,%edx @0x1408af949), zeroes [container+8];
     iterates the 4 root slots. E8 census: insert 19 sites (above);
     teardown 0x1408e2950 has 2 callers (self @0x1408e299e +
     wrapper @0x1408af944) -- teardown reachable ONLY via the
     wrapper, same as insert's 0x1408af850 wrapper (whose own
     callers were not censused this session; insert's direct callers
     above include tile code calling 8e2840 directly, bypassing the
     wrapper, because they already hold slot/key/span). CAVEAT:
     payload-destructor field semantics (+0x50 helper, string pairs)
     inferred from free/zero patterns only; B/render lane to confirm
     if the payload type matters.

  5. **Perf/bug notes (no patch).** (a) Collect's balanced descent
     (finding 1) means worst-case per-query cost is the full-tree
     walk when the query box covers the world -- bounded by range
     rejects elsewhere; no change warranted and none proposed.
     (b) Teardown's span<=2 cutoff (finding 4) skips recursion into
     the bottom level but still visits every span-2 node (up to
     4096 per root quadrant) -- a one-time container clear, not a
     per-frame cost; no action. (c) No new bug shape found this
     session; the s43 "anomaly" was a decode error, now corrected
     with instruction-level evidence. Standing proposals unchanged
     (s13 sea-floor copy, s17-20 dims clamp, s24/s25 list0 alloc),
     all pending human review; s37 fix (b) remains withdrawn (s38).

- Proposed fixes: none applied (read-only; no patch proposed). s43's
  implied "span anomaly" is retracted (finding 1) -- do NOT patch
  cs; it is already span>>1. Standing proposals unchanged: s13
  sea-floor copy, s17-20 dims clamp, s24/s25 list0 alloc count 4
  (all pending human review).

- Exact next steps for the following session:
  1. PARKED (do not re-census, needs Ghidra/dynamic worker): host+0x12200
     drain, body+0x238 consumer, entry+0x178 reader. hf+0xc8 CLOSED
     (s37/s38). body+0x510/+0x528 lifecycle CLOSED (s40). Cell install
     path CLOSED (s41). Tile scatter/create chain CLOSED (s42).
     Overlap scan 8e2570 CLOSED (s43+s44: span rule corrected to
     span>>1; insert/teardown/wrappers decoded s44). Do not re-open
     the quadtree span question without new contradictory evidence.
  2. G/A/B handoffs outstanding (s30/s33/s34/s39/s41): vt 0x140baf030 RTTI
     name, G's cef64f note, 3919b0 flag off-by-one (E settled s33),
     0x1403f1fa0 23KB-body refutation for B (s39), deferred-event
     application for B (s41). CORRECTION to the s43 B-note: there is
     NO negative-quadrant overlap miss in 8e2570 (finding 1) -- B
     needs no runtime trace for this. Await responses; no E action
     until then.
  3. Still open: 49bb80 containers beyond decoded reset/clear fragments
     (B lane); definition+0x58 (B); sea-floor fix (s13) coordination
     with G; dims clamp (s17-20) and list0 alloc (s24/25) still pending
     human review; editor flag byte [[editor+0xe38]] writers (B lane,
     s32). Optional small E-lane follow-up if wanted: census callers
     of wrapper 0x1408af850 (insert) / 0x1408af900 (teardown) to map
     which subsystems own tile-grid containers; decode payload+0x50
     helper 0x1408b9170 (134B). Restore PROGRESS-E sessions 1-12 if
     transcripts surface; keep appending (do not overwrite).

## 2026-12-09 15:52 UTC (session 45)

- What I looked at this session: FOCUS.md, ../GOAL.md, PROGRESS-E sessions
  13-44 (session 44 next-step 3 optional follow-up taken: census callers
  of wrappers 0x1408af850/0x1408af900 + decode 0x1408b9170). No Ghidra/REA
  per FOCUS; objdump + python/pefile (.pdata via PhysicsWorks/scripts/
  progress.py parse_pe, full-.text E8/E9 census, JT parse at
  0x1408682bc) only. Binary SHA-256 re-verified
  d854d69835917fc538e1a47216679729d26550ac96f94fead69109d8480c86e0.
  New scratch in /root/stormworks-re/worker-E/: e45_scan.py/.txt(out),
  e45_8b9170_full.txt, e45_8af980_full.txt, e45_861900_ctx.txt,
  e45_861b80_ctx.txt, e45_5f3c90.txt, e45_8b9080.txt, e45_8b9200.txt,
  e45_8b92b0.txt, e45_2208e0.txt, e45_8ec560.txt, e45_86e0a0.txt.
  SYMBOLS-E/TYPES-E session-45 blocks appended (last line wins).

- Concrete findings:

  1. **`0x1408b9170` (134B .pdata) is a generic hash-ring clear for
     0x30-byte elements, NOT a tile-payload-specific helper.**
     Header {buckets@+0, cap@+8, off@+0xc, size@+0x10}; per elem i:
     slot=(off+i)%cap via `divl` @0x1408b9197, elem at
     buckets+slot*0x30 via `(slot*3)<<4` @0x1408b919a-9e; if
     [elem+0x18]!=0 free it via 0x1409b6ac0 @0x1408b91b3 and zero
     @+0x18 @0x1408b91b8; after the loop frees buckets @0x1408b91cc
     and zeroes the header (off zeroed ONLY when cap==0 @0x1408b91dd
     -- the same asymmetry as the other ring clears). Full-.text E8
     census (e45_scan.py): exactly 5 callers, zero E9, zero qword/
     vtable refs --
     (a) teardown payload+0x50 @0x1408e29d9 (`lea 0x50(%rbx)` @0x1408e29d5);
     (b) type-72 payload+0x50 clear @0x140861cda in dispatcher
         0x14085f6a0 (`lea 0x50(%rbx)` @0x140861ccf, rbx=fresh payload);
     (c) stream codec 0x1402208e0 @0x140220a78 (`lea 0x58(%rsi)` --
         payload+0x58 ring, a DIFFERENT field, see finding 4);
     (d) 15B thunk 0x1408b92b0 @0x1408b92b4 (forwards rcx unchanged);
     (e) generic 0x90-elem container clear 0x1408ec560 @0x1408ec5c8
         (`lea 0x58(%rbx)`, stride 0x90 via `(slot*9)<<4` @0x1408ec59a).
     The element layout is now pinned by its append sibling
     `hash_ring_append_48byte_elem 0x1408b9200` (134B .pdata): grow
     0x1408e5280 (max(32,2cap)) @0x1408b922a, slot=(off-1+newsize)%cap
     via div @0x1408b9244, zeroes qwords @+0/+8/+0x10 @0x1408b9259-60,
     empty-inits the string at elem+0x18 via pw_str_reset_empty
     0x14017b550 @0x1408b926f, zeroes dword @+0x28 @0x1408b9275.
     Getter `hash_ring_get_48byte_elem 0x1408b9290` (22B fragment,
     NO .pdata entry) computes the same slot via divl @0x1408b9297.
     So payload+0x50 is a ring of 0x30B records each holding one
     empty-init string at +0x18 (plus a dword at +0x28 the type-72
     path copies from the source record @0x140861d44-47) -- the
     teardown's `helper 0x1408b9170(payload+0x50)` call (s44 finding 4)
     is now fully explained, and TYPES-E's `subobj_50` placeholder
     is superseded by `e_hash_ring_48elem` (s45 TYPES block).
     Sibling `0x1408af980` (134B .pdata) is the same clear shape at
     0x50B stride (`(slot*5)<<4` @0x1408af9aa-ae, frees elem+0x40
     @0x1408af9c3): ZERO E8 callers, exactly 2 E9 tail-callers in the
     CRT region (@0x140a64b16, @0x140a69f46, both outside .pdata) --
     recorded so the two clears are not conflated.

  2. **Wrapper `tile_grid_insert_at_cell 0x1408af850` has exactly ONE
     E8 caller image-wide: wire type 72 in dispatcher 0x14085f6a0.**
     Census: 1 E8 @0x140861b6e, 0 E9, 0 qword refs. The call sits in
     the type-72 case @0x140861900 (JT 0x1408682bc idx71 -> 0x140861900,
     verified by pefile JT parse this session; type 67 case @0x1408618e8
     immediately precedes it and keeps its s13/s42 meaning). Setup
     (@0x140861b61-6e): rcx=rsi = slot0 of the ring at world+0x18010
     obtained via getter 0x1408b9060(0) @0x140861b0d (22B fragment,
     0x28B-elem twin of 8b9290); rdx=rbx = freshly allocated 0x88
     payload (alloc @0x140861aea via 0x14095ca68, ctor
     0x14086e0a0 @0x140861afe -- finding 5); r8 = &pair local built
     from event-record ints scaled by xmm12 via 0x140175490/460
     @0x140861a80/ae5. The payload is created ONLY when the sibling
     count [r14d]==0 (@0x140861b73 jne skip); otherwise a payload
     already in the sibling list at world+0x18028 is reused. After
     insert the case fills payload fields from the event record:
     +0x18/+0x1c from [rec+0x1c]/[rec+0x20] @0x140861b93-a7, byte
     +0x80 from [rec+0x88] @0x140861bb5-bc, dword +0x84 from
     [rec+0x8c] @0x140861bcd-d3, then rebuilds the +0x20 and +0x38
     sublists via 0x14089dbf0 @0x140861bf6/c66 + per-elem copies
     (0x1408d7120/0x140175e60 @0x140861c31-3c / @0x140861ca1-ac) from
     the record's +0x28/+0x40 sublists, and finally clears payload
     +0x50 via 8b9170 @0x140861cda and refills it from the record's
     +0x58 sublist via 8b9200+8b9290 @0x140861d03/d1d/d3f (dword
     copy @+0x28 @0x140861d44-47). CONSEQUENCE for s44's open
     question: the wrapper path is the NETWORK tile-create path
     (server->client type 72), disjoint from the worldgen/tile-create
     family (57afc0/57b280/579670/584a80) which calls the raw
     quadtree insert 0x1408e2840 directly (19 E8 sites re-censused
     this session, unchanged from s44). So "which subsystems own
     tile-grid containers" resolves to two distinct owners: world+
     0x18010/+0x18028 (network-applied payloads, this case) vs the
     worldgen placement table's own tree slots (raw-insert callers).

  3. **Wrapper `tile_grid_clear_all 0x1408af900` has exactly 4 E8
     callers (0 E9, 0 qword).**
     (a) Type-72 reset: @0x14086194d and @0x14086195f, both with
         rcx = slot0/slot1 of world+0x18010 via 0x1408b9060(0) then
         (1) @0x140861945/957 -- the case clears BOTH grid slots
         before rebuilding (edx 0 then 1 @0x140861940/952). Then it
         drops the sibling list header at world+0x18028 via
         0x14089dbf0 @0x140861964-6b.
     (b) Worldgen teardown `worldgen_tile_trees_clear 0x1405f3c90`
         (197B .pdata, NEW name): per-elem rcx into the +0x28 ring
         (cap+0x30/off+0x34/size+0x38, stride 0x28 via
         `(slot*5)<<3` @0x1405f3d0a-12) @0x1405f3d16, after clearing
         subobjects at +0xb8/+0xa0/+0x88/+0x70 via
         0x1408b8c90/8d60/8e00/8ed0 @0x1405f3cae-cc4 and the +0x40
         string; tail call 0x1408b9d10(obj) @0x1405f3d3f.
     (c) Generic ring clear `tile_grid_trees_clear_all 0x1408b9080`
         (124B .pdata, NEW name) @0x1408b90b5: same 0x28-stride walk
         (`divl` @0x1408b90a7, `(slot*5)<<3` @0x1408b90aa-b1), then
         frees the ring buckets @0x1408b90c9. Its append sibling is
         `hash_ring_append_40byte_elem 0x1408b9100` (97B .pdata,
         grow 0x1408e1290 @0x1408b9126, zeroes 3 qwords @0x1408b9150-57);
         the 8B-elem append `0x1408b8fa0` (80B .pdata, grow
         0x1408e2260 @0x1408b8fc6) serves the world+0x18028 sibling
         push @0x140861b80-85 (`mov %rbx,(%rax)` stores the payload
         ptr into the appended slot).
     Note the container argument threaded through all three callers
     is the 0x28B tree-holder base (root ptr at +8 per s44), reached
     either as a ring element or as world+0x18010 slot0/1 -- NOT the
     world object itself. The earlier s44 wording "wrapper
     0x1408af900(container)" stands; this session pins who passes
     what.

  4. **Payload+0x58 ring is a SEPARATE field from +0x50 (codec path).**
     `tile_grid_payload_stream_codec 0x1402208e0` (629B .pdata, NEW
     name) is a bidirectional stream codec keyed on stream+0x14
     (0=read, 1=write): read path takes qword @+0x10 @0x140220915,
     dwords @+0x18/+0x1c/+0x20 @0x140220948/978/a8, strings @+0x28/
     +0x40 via 0x1408f84e0 @0x1402209c6/d2, flag byte -> +0x88
     @0x140220a28, dword -> +0x8c @0x140220a44; then CLEARS the
     +0x58 ring via 8b9170 @0x140220a78, reads a u16 count (rejects
     count-1 > 0x7fff @0x140220abd-c5 -- the same 0x8000 bound as
     the microprocessor placed-record stream s18), and appends/
     fills via 8b9200 @0x140220ad4 + 0x14093d790 @0x140220adf.
     Write mode mirrors it (count word from [+0x68], elems via
     divl @0x140220b1a). The +0x58 ring therefore belongs to the
     payload's SERIALIZED form, while +0x50 (finding 1) is the
     type-72 EVENT sublist -- same helpers, different fields;
     TYPES-E s45 records both without merging them. The codec's
     owner class/vtable was NOT identified this session (no caller
     census taken for 0x1402208e0); the +0x70 tail field follows the
     ring via the next call @0x140220b35 (truncated dump).

  5. **Payload ctor `tile_grid_payload_ctor 0x14086e0a0` (137B .pdata)
     confirms payload is 0x88 with an empty name string at +0.**
     Zeroes qwords/dwords @+0x10..+0x78, byte 0 @+0x80, dword 0
     @+0x84; the +0 string is built by pw_str_reserve 0x14017ca10
     (len 1) @0x14086e0be + memcpy 0x1409a1120 from the single-NUL
     literal at 0x140ae18ee @0x14086e0d4 (byte-verified this session:
     data[off]==0x00, next literal "%s: %s"). This matches the
     teardown's final `free([payload])` + zero @+0x8 @0x1408e2a15-22
     (s44) and the type-72 path's later field fills at +0x18/+0x80/
     +0x84 (finding 2) -- payload+0x00 is the name string, payload+
     0x08 its length/capacity companion. Sole observed caller:
     @0x140861afe (fresh alloc). Caller census for 86e0a0 itself not
     taken this session.

  6. **Negative / housekeeping.** Zero qword (vtable-slot) references
     to 8af850/8af900/8b9170/8af980 anywhere in the image (file-wide
     qword scan, e45_scan.py) -- all four are direct-call-only
     helpers. The two fragment getters 0x1408b9060/0x1408b9290 have
     NO .pdata entries (containing()==None, verified); they are
     recorded in SYMBOLS-E with that caveat rather than as
     standalone entries. No rejected-line risk: every cited address
     above was checked against parse_pe (entry==containing, size>0)
     except the two flagged fragments. REJECTED.txt E-lines unchanged
     (only the s27 inside-function line, already corrected s29).

- Proposed fixes: none applied (read-only; no patch proposed).
  Perf/bug notes for a human (no change without counts):
  (a) Type-72 case cost: every type-72 event (a) clears BOTH
      world+0x18010 grid slots via full teardown 8af900 (which walks
      every occupied span-2 node, s44), (b) allocates+ctors a fresh
      0x88 payload (2 heap allocs: 0x20-string reserve + 0x88 block),
      and (c) rebuilds +0x20/+0x38/+0x50 sublists element-by-element
      with 2x divl + 2x 0x1408d7120 calls each. On a burst of type-72
      events (island purchase/activation storm) this is O(events x
      grid-occupancy) -- worth profiling if world-load hitches
      correlate with tile-event bursts; no change proposed.
  (b) The dual-list shape (fresh payload only when sibling count
      [r14d]==0, else reuse @0x140861b73) means repeat type-72
      events for the same cell reuse the payload in world+0x18028
      instead of allocating -- but the +0x50 ring is still cleared
      and refilled every time via 8b9170+8b9200. If the sublist is
      typically unchanged between events this is wasted churn;
      left as an observation only.
  Standing proposals unchanged (s13 sea-floor copy, s17-20 dims
  clamp, s24/s25 list0 alloc count 4), all pending human review.

- Exact next steps for the following session:
  1. PARKED (do not re-census, needs Ghidra/dynamic worker): host+0x12200
     drain, body+0x238 consumer, entry+0x178 reader. hf+0xc8 CLOSED
     (s37/s38). body+0x510/+0x528 lifecycle CLOSED (s40). Cell install
     path CLOSED (s41). Tile scatter/create chain CLOSED (s42).
     Overlap scan 8e2570 CLOSED (s43+s44). Tile-grid wrappers +
     payload+0x50 helper CLOSED (s45: sole type-72 caller, +0x58
     codec separation). Do not re-open without new evidence.
  2. G/A/B handoffs outstanding (s30/s33/s34/s39/s41) unchanged --
     await responses. One new cross-lane note: wire type 72's
     payload (0x88, ctor 86e0a0, codec 2208e0) is NOT yet tied to a
     vtable/class name; if G/F identify the type-72 event class,
     the +0x50/+0x58 ring fields above give its serialized shape.
     Coordinate sea-floor fix (s13) with G unchanged.
  3. Still open: 49bb80 containers beyond decoded reset/clear
     fragments (B lane); definition+0x58 (B); dims clamp (s17-20)
     and list0 alloc (s24/25) pending human review; editor flag
     byte [[editor+0xe38]] writers (B lane, s32). Small optional
     E-lane follow-ups if wanted: census callers of ctor 86e0a0 /
     codec 2208e0 to name the payload's owner class; dump the
     +0x70 tail of codec 2208e0 (truncated at @0x140220b35 this
     session); decode 0x14093d790 (per-elem codec fill).
     Restore PROGRESS-E sessions 1-12 if transcripts surface; keep
     appending (do not overwrite).


## 2026-12-09 16:03 UTC (session 46)

- What I looked at this session: FOCUS.md, ../GOAL.md, PROGRESS-E sessions
  44-45 (s45 next-step 3 follow-ups taken: census callers of ctor
  86e0a0 / codec 2208e0, dump codec +0x70 tail, decode 0x14093d790).
  No Ghidra/REA per FOCUS; objdump + python/pefile (.pdata via
  PhysicsWorks/scripts/progress.py parse_pe, full-.text E8/E9 census,
  lea-scan, MSVC RTTI/COL parse) only. Binary SHA-256 re-verified
  d854d69835917fc538e1a47216679729d26550ac96f94fead69109d8480c86e0.
  New scratch in /root/stormworks-re/worker-E/: e46_scan.py/.txt(out),
  e46_scan2.py/_out.txt, e46_2208e0_full.txt, e46_220b60.txt,
  e46_93d790.txt, e46_2207b0.txt, e46_1889c0_full.txt, e46_8f84e0.txt,
  e46_8f86c0.txt, e46_8f8820.txt, e46_8d4380.txt, e46_8b92b0_full.txt,
  e46_229c00_ctx.txt, e46_853868_ctx.txt, e46_853a00.txt.
  SYMBOLS-E/TYPES-E session-46 blocks appended (last line wins).

- Concrete findings:

  1. **`tile_grid_payload_ctor 0x14086e0a0` has exactly ONE E8 caller
     binary-wide: the type-72 case @0x140861afe** (full-.text census,
     e46_scan.py: 1 E8, 0 E9, 0 qword refs). No lea-to-vtable or other
     construction sites exist for the 128B payload -- it is a plain
     case-local alloc in dispatcher 0x14085f6a0, NOT an RTTI class
     instance. CLOSES s45's "sole observed caller" caveat.

  2. **Codec `0x1402208e0` owner class FOUND (RTTI-verified):
     `c_server_to_client_event_initialise_map_data`.** Its only
     callers (2 E8, 0 E9, 0 qword) are both inside parent
     `0x140220b60` (261B .pdata, dump e46_220b60.txt), which is the
     SOLE slot (slot0) of vtable `0x140ba0aa8`: COL qword at
     `0x140ba0aa0` = `0x140beea88`, TypeDescriptor
     `0x140cd4020` name ".?AUc_server_to_client_event_initialise_map_data@@"
     (pefile RVA parse); qwords at vt+8 onward are string bytes, not
     vtable entries (single-slot vtable, same shape as F's handshake
     finds). Parent body (rcx=event, rdx=stream): read mode
     (stream+0x14==0) clears the ring at event+0x10 via 0x1408ec560
     @0x140220b84, reads u16 count (rejects count-1>0x7fff
     @0x140220bd1), per element appends via 0x1408d4380 @0x140220bda
     then calls 2208e0(elem) @0x140220be5; write mode writes u16 size
     from [event+0x20] @0x140220bf6 and iterates elements calling
     2208e0 @0x140220c39 (stride 0x90 via `(slot*9)<<4`). Tail:
     `jmp 0x1408f8820(stream, event+0x28)` @0x140220c60 -- 8B-elem
     ptr-ring exchange for the event's +0x28 sibling list (finding 3
     helper). Creation sites (lea-to-vtable scan, exactly 2):
     factory 0x140228c00 @0x140229c06 (alloc 0x40, wire imm
     `movq $0x48,0x8(%rax)` @0x140229bfe) and apply-path 0x140852eb0
     @0x140853868 (alloc 0x40, wire 0x48 @0x140853860) -- wire code
     0x48 = decimal 72, i.e. the SAME wire type 72 whose dispatch
     case @0x140861900 builds the 0x88 tile-grid payload (findings
     1/4). Cross-check: CONFLICTS.md has no entry for any of these
     addresses; no other worker has named 2208e0/220b60/86e0a0.

  3. **Codec tail CLOSED (s45 truncation @0x140220b35 resolved).**
     Tail target is `0x1408f86c0` (348B .pdata, dump e46_8f86c0.txt):
     `lea 0x70(%rsi),%rdx; jmp 0x1408f86c0` @0x140220b35-50 exchanges
     the ring header at elem+0x70 (0x28B records): read clears (free
     list @0x1408f86df-e2), u16 count (reject >0x7fff @0x1408f8739),
     appends records (grow 0x1408e1290 @0x1408f876c, zero qwords
     @+0/+8/+0x10 + dword @+0x18 + byte @+0x1c + dword @+0x20) and
     fills each with fragment codec `0x1402207b0` (no .pdata entry;
     dump e46_2207b0.txt: 0x18B blob @+0x00 guarded >=0x18, guard
     dword @+0x18, bool byte @+0x1c ==1-normalized @0x14022084e-53,
     dword @+0x20). Siblings decoded same session: `0x1408f84e0`
     (477B .pdata) exchanges 0x18B-record rings at elem+0x28/+0x40
     (inline 0x18B blob copy, grow 0x1408e1930); `0x1408f8820` (418B
     .pdata) exchanges 8B-elem ptr rings (in 220b60 tail above; count
     reject @0x1408f88a2). All three are stream+0x14-mode-dispatched
     read/write mirrors with the same count bounds (0x7fff/0x1fff
     family).

  4. **CORRECTION to s45: codec 2208e0 operates on 0x90B wire
     elements, NOT the 0x88 tile-grid payload.** The 0x90 elem
     (append-ctor `0x1408d4380`, 215B .pdata, dump e46_8d4380.txt)
     duplicates the 86e0a0 ctor body (empty name string @+0 via
     reserve+memcpy NUL @0x140ae18ee @0x1408d43e6-fc, zeros) and adds
     byte @+0x88 + dword @+0x8c; callers: 220b60 @0x140220bda and
     apply-path 0x140852eb0 @0x140853a88 (per-tile fill: +0x10 from
     slot table @0x140853acd, +0x88 byte from holder+0xcd
     @0x140853ad9, +0x8c dword from holder+0xd0 @0x140853ae7,
     +0x18/+0x1c/+0x20 dwords from holder @0x140853a97-a3 -- the
     wire->tile-holder mapping, E-lane). Full 2208e0 field map
     (elem-relative): +0x00 string16 via 0x1401889c0 @0x1402208fb
     (F's net_stream_exchange_string16, 0x1fff bound @0x140188a35);
     +0x10 qword @0x140220915; +0x18/+0x1c/+0x20 dwords
     @0x140220948/978/a8; +0x28/+0x40 0x18B-rec rings via 8f84e0
     @0x1402209c6/d2; byte +0x88 bool @0x140220a28; dword +0x8c
     @0x140220a44; CLEAR ring at elem+0x58 via 8b9170 @0x140220a78
     (hdr buckets@+0x58/cap@+0x60/off@+0x64/size@+0x68 -- note
     cap/off/size dwords are at elem offsets +0x60/+0x64/+0x68,
     same numbers s45 printed, but on the 0x90 elem, not the
     payload); u16 count reject >0x7fff @0x140220abd-c5; per entry
     8b9200 @0x140220ad4 + 93d790 @0x140220adf. So the wire element
     and the applied tile-grid payload are two distinct types
     sharing a ctor prefix; s45's "+0x58 ring" and "+0x70 tail" are
     elem+0x58/elem+0x70. The s45 +0x50-ring decode (type-72 event
     sublist on the 0x88 payload) stands unchanged.

  5. **`0x14093d790` (169B .pdata) decoded: per-entry codec for the
     0x30B entries of the elem+0x58 ring.** Body (dump
     e46_93d790.txt): 0x18B blob @+0x00 (guard remaining>=0x18
     @0x14093d79a, silent-skip short streams -- same shape as the
     93d6e0 blob transfer), string16 @+0x18 via 0x1401889c0
     @0x14093d7df, dword @+0x28 (guard >=4 @0x14093d7ea/816). Sole
     callers: 2208e0 read @0x140220adf + write @0x140220b29. Entry
     layout now pinned: {blob18 @+0x00, string16 @+0x18 (buf@+0x18,
     len@+0x20, cap@+0x24), dword @+0x28} -- matches the s45
     e_hash_ring_48elem shape (string at +0x18) with the +0x00..0x17
     blob the s45 append-ctor left as zeroed qwords. CLOSES s45's
     "decode 0x14093d790" follow-up.

  6. **Negative / housekeeping.** Zero qword (vtable-slot) refs to
     86e0a0/2208e0/93d790/8f84e0/8b92b0; 220b60 has exactly 1 qword
     ref (its vtable slot). Fragment 0x1402207b0 has NO .pdata entry
     (containing()==None, verified) -- recorded in SYMBOLS-E with
     that caveat, not as a standalone function entry. The 21B getter
     fragment 0x1408d4460 (0x90-elem) likewise has no .pdata entry.
     REJECTED.txt E-lines unchanged (only the s27 inside-function
     line, corrected s29). No CONFLICTS.md entries in this lane
     (verified: no other worker named these addresses).

- Proposed fixes: none applied (read-only; no patch proposed).
  Perf/bug notes for a human (no change without counts):
  (a) The initialise_map_data serialize (220b60) clears and
      re-appends the full 0x90-elem ring on every read/write with
      per-elem divl index math (write path @0x140220b1a) and
      per-entry string16 exchanges (1889c0 per-byte read loop,
      up to 0x1fff bytes each). On a full-map initialisation
      (thousands of tiles) this is O(tiles x string_bytes) with
      a div per element -- consistent with known long world-load
      times; no change proposed without profiling.
  (b) The apply path (0x140852eb0) fills 0x90 elems from tile
      holders field-by-field (@0x140853a97-ae7) including coord
      range gates (gx-0xb8<=0x1f etc. @0x140853a65-7f); elems
      outside the gate are silently skipped from the wire form.
      Observation only; behaviour matches the dims-clamp family
      (s17-20) already flagged for human review.
  Standing proposals unchanged (s13 sea-floor copy, s17-20 dims
  clamp, s24/s25 list0 alloc count 4), all pending human review.

- Exact next steps for the following session:
  1. PARKED (do not re-census, needs Ghidra/dynamic worker): host+0x12200
     drain, body+0x238 consumer, entry+0x178 reader. hf+0xc8 CLOSED
     (s37/s38). body+0x510/+0x528 lifecycle CLOSED (s40). Cell install
     path CLOSED (s41). Tile scatter/create chain CLOSED (s42).
     Overlap scan 8e2570 CLOSED (s43+s44). Tile-grid wrappers +
     payload+0x50 helper CLOSED (s45). Payload owner class + codec
     tail + per-elem fill CLOSED (s46: wire owner =
     c_server_to_client_event_initialise_map_data vt 0x140ba0aa8;
     86e0a0 confirmed sole-caller; 2207b0/8f86c0 tail decoded;
     93d790 entry layout pinned; s45 +0x58/+0x70 offsets CORRECTED
     to 0x90-elem-relative). Do not re-open without new evidence.
  2. G/A/B handoffs outstanding (s30/s33/s34/s39/s41) unchanged --
     await responses. One new cross-lane note: the RTTI class
     c_server_to_client_event_initialise_map_data (wire 72) is now
     named; F/G netcode lane may want the parent->elem 0x90 layout
     (TYPES-E s46) for their event tables. Coordinate sea-floor
     fix (s13) with G unchanged.
  3. Still open: 49bb80 containers beyond decoded reset/clear
     fragments (B lane); definition+0x58 (B); dims clamp (s17-20)
     and list0 alloc (s24/25) pending human review; editor flag
     byte [[editor+0xe38]] writers (B lane, s32). Optional small
     E-lane follow-ups if wanted: decode parent factory
     0x140228c00 dispatch table around @0x140229bfe (wire-code ->
     class map for neighbouring initialisation events, F lane
     overlap -- coordinate before starting); decode apply-path
     0x140852eb0 remainder after @0x140853c00 (holder->elem fill
     tail + sibling-list build @+0x28/@0x1408538db); census
     0x1408d4380 getter fragment 0x1408d4460 callers.
     Restore PROGRESS-E sessions 1-12 if transcripts surface; keep
     appending (do not overwrite).

## 2026-12-09 16:13 UTC (session 47)

- What I looked at this session: FOCUS.md, ../GOAL.md, PROGRESS-E sessions
  13-46 (full arc re-read; FOCUS.md's in-dir PROGRESS-E path is stale --
  live file is /root/stormworks-re/PROGRESS-E.md, sessions 13-46; in-dir
  sessions 1-12 still missing), SYMBOLS-E/TYPES-E tails, CONFLICTS.md
  (E rows: 0x140852eb0/0x14085f6a0 vs A/K/G/J -- names left as-is this
  session, no re-verification claimed; 0x140228c00 already F/G/J-named,
  no conflict), REJECTED.txt (4 lines; E:383 0x140790f26 stale-fixed
  s29). Took all three session-46 next-step-3 follow-ups: (a) factory
  0x140228c00 dispatch table around @0x140229bfe; (b) apply-path
  0x140852eb0 remainder after @0x140853c00 (holder->elem fill tail +
  sibling-list build @+0x28/@0x1408538db); (c) census 0x1408d4460
  getter callers (s46 left it as "0 callers" from a broken grep).
  No Ghidra/REA per FOCUS; objdump + python/pefile (.pdata via
  PhysicsWorks/scripts/progress.py parse_pe, full-.text raw rel32
  E8/E9 census, JT parse @0x14022b3c4, RTTI COL/TD parse) only.
  Binary SHA-256 re-verified
  d854d69835917fc538e1a47216679729d26550ac96f94fead69109d8480c86e0.
  New scratch in /root/stormworks-re/worker-E/: e47_852eb0_full.txt
  (0x140852eb0-0x140856000, 3154 lines, 230 E8 calls in fn),
  e47_228c00.txt (0x140228c00-0x14022b000), e47_8d4460.txt,
  e47_factory_map.txt (196-wire map), e47_head.txt.
  SYMBOLS-E/TYPES-E session-47 blocks appended (last line wins).

- Concrete findings:

  1. **`0x140852eb0` REMAINDER DECODED (12144B, next-start
     0x140855e20; CLOSES s46 next step 3b).** Event blocks in order
     (alloc size, wire imm @+8, vt): 0x30/0x06 @0x14085334b,
     0x58 event @0x140853459, 0x43(67) island positions
     @0x1408535a0 (s46), 0x48(72) map data @0x140853860
     vt 0x140ba0aa8, 0x44(68) init_tile @0x140853983
     vt 0x140b15010 (alloc 0x30 @0x140853972, gated
     `[owner+0xa0]==0` @0x14085394a jne-skip; fields:
     +0x10=[holder+0xc], +0x14=[holder+0x10], string
     @+0x18 copied from holder+0xd8/+0xe0 len via
     0x14017ca10+0x1409a1120 @0x1408539c2-e5, byte @+0x28 =
     [holder+0xcd] via stack slot [rbp+0x138]
     @0x14085395f-66/9fb), 0x3e(62) @0x1408542a7
     vt 0x140b79a90 alloc 0x20, 0x42(66) @0x1408543da
     vt 0x140b852e0 alloc 0x20, 0x41(65) @0x140854ccc
     vt 0x140af7820 alloc 0x70 (six swap blocks
     @0x140854d0e-f06 exchanging ring hdrs with locals),
     0x4d(77) @0x140854fca vt 0x140b9d320 alloc 0x28
     (arg = [elem+0x98]), 0x7a(122) @0x140855174 alloc
     0x28, 0x80(128) @0x14085526f vt 0x140b57920 alloc
     0x28 (+ fill from int ring at world+0xcdbd8
     @0x1408551f0-246), 0x03 @0x1408555c8. Tail: tag69
     queue via 0x14022e240 @0x140853f40 gated
     `[owner+0xa0]==0`; peer fan-out 0x14022fd80
     @0x140855149; type3 queue 0x14022b6e0
     @0x1408559d5; 35x settings getter 0x140296940
     block @0x140855acc-d73 -> 0x14022f470 event
     @0x140855d73; fn ends tail-jmp 0x14022e670
     @0x140855e0e (no ret in-range; epilogue at
     @0x140855df3-fa restore + jmp).
     - Wire-72 block @0x140853845: alloc 0x40
       @0x140853851 (`mov $0x40,%ecx`), wire 0x48
       @0x140853860, vt 0x140ba0aa8 @0x140853868,
       zero rings event+0x10 (lea @0x140853872,
       stores @0x14085387a-883) and event+0x28
       (**lea @0x140853888 `lea 0x28(%rdi),%rax`,
       stored to [rbp+0x20] @0x14085388c, zeroed
       @0x140853890-897, NEVER filled in the block**
       -- the s46 "sibling-list build @+0x28" is a
       no-op zeroing; the eager sibling fill does not
       exist), ptr pushed into owner outbound ring
       [owner+0x108] @0x1408538db (`mov %rdi,
       (%rax,%rdx,8)` with rbx=[owner+0x108]
       @0x140853845, grow 0x1408e2260 @0x1408538ba).
     - Per-holder fill (loop head @0x1408538f0,
       counter [rbp+0x148]): holder gate
       `[holder+0xcc]!=0` @0x140853b2b (`cmpb $0x0,
       0xcc(%rsi); je 0x140853c6f`) -> ring28
       (holder ring @holder+0x38 cap@+0x40
       filtered `[rec+0x80]==6` @0x140853b67, grow
       0x1408e1930 max32 @0x140853b99, copy qwords
       [src+0x60/68/70] @0x140853bd4-e9) and ring40
       (duplicate copy @0x140853c48-5d, grow
       @0x140853c0d); THEN -- CORRECTION to s46 --
       **ring70/ring58 are NOT gated by +0xcc**:
       ring70 loop @0x140853c6f (`edi<[holder+0x90]`
       @0x140853c72, grow 0x1408e1290 max32
       @0x140853caa, copy 0x38-src qwords
       @0x140853d09-1d, `1.0f/[src+0x30]` f32
       @0x140853d8f-95 with xmm6=1.0f loaded
       @0x1408538e8) runs whenever the loop is
       reached; ring58 loop @0x140853db1
       (`[holder+0x78]` count @0x140853db4, append
       via 0x1408b9200 @0x140853dc6, 0x30B stride
       `(sx+sx*2)<<4`, string16 @+0x18 via
       0x14017ca10+0x1409a1120 @0x140853e38-56).
       s46's TYPES note "ring28/ring40 gated" is
       superseded for ring70/58 (SYMBOLS-E/TYPES-E
       s47 blocks). Elem scalar fill
       @0x140853a97-ae7 (s46) re-verified in dump.

  2. **FACTORY `0x140228c00` DISPATCH TABLE FULLY MAPPED (10976B,
     next-start 0x14022b6e0; CLOSES s46 next step 3a).** Read
     dispatch @0x140228d49: `type-1 <= 0xc3` via JT
     0x14022b3c4 (IB-relative, 196 entries parsed;
     full map in e47_factory_map.txt). Two families:
     (a) INLINE cases (majority): alloc + `movq $imm,
     0x8(%rax)` + vt lea + zero-init + slot0 call.
     E-lane-relevant: wire 62 @0x140229c9f alloc r13-
     sized imm 0x3e vt 0x140b79a90
     `c_server_to_client_event_load_tree_states`
     (RTTI TD-verified s47), 65 imm 0x41 vt
     0x140af7820 `..._load_env_state`, 66 imm 0x42
     vt 0x140b852e0 `..._load_oil_spill_states`
     (alloc via r13 @0x140229da5), 67 imm 0x43 vt
     0x140b60c00 `..._initialise_island_positions`,
     68 imm 0x44, 69 imm 0x45, **72 imm 0x48
     @0x140229bea vt 0x140ba0aa8
     `..._initialise_map_data`** (the s46 neighbours);
     also 1 chat 0x30/0x140b4d678, 2 voice
     0x50/0x140b51ac0, 3 player_connected
     0x30/0x140b6b6b8, 52 contact 0x40/0x140baf030,
     53 damage 0x30/0x140b83960, 77 add_object
     0x28/0x140b9d320, 128 set_inventory
     0x28/0x140b57920. (b) DELEGATE stubs (wires
     54-61, 121, 122, 125-127, 129-132, 141,
     146-159, 162-169, 171-196): 6 insns
     (`mov %rsi,%rdx; call 0x1408f8xxx; mov %rax,%rdx;
     mov %rdi,%rcx; call 0x1408f4750; jmp exit`) --
     the helper constructs the event (alloc+imm+vt+
     slot0), e.g. wire54 -> 0x1408f8c80 (alloc 0x40,
     imm 0x36, vt 0x140b53948 @0x1408f8c9f-b0),
     wire121 -> 0x1408f8cf0 (0x18, 0x79,
     0x140b51350), wire122 -> 0x1408f91e0,
     wire125 -> 0x1408f9090 (0x30, 0x7d,
     0x140b57778). NOTE wire43 case @0x1402295e0 is
     a ctor-call (`0x14021f920` remove_vehicle),
     not an inline imm -- recorded in map. F/G/J
     names for 0x140228c00 retained (no new E name;
     CONFLICTS.md has no 0x140228c00 row beyond
     their coordination). Zero direct E8 callers
     (tail-jmp @0x14023c246 only, per F/G/J lines).

  3. **GETTER `0x1408d4460` CENSUS CORRECTED + CLOSED (s46
     "0 callers" was a broken grep).** Fragment at
     0x1408d4460-475 (NO .pdata entry,
     containing()==None verified; dump
     e47_8d4460.txt): `slot=(off+idx)%cap` via
     `divl 0x8(%rcx)` @0x1408d4467, `elem =
     buckets+(slot*9)<<4` (stride 0x90)
     @0x1408d446a-472, ret. Raw rel32 E8 census over
     .text (binary scan, not text grep -- the s46
     text-grep counted 0 because e28_fulltext.txt
     escapes tabs): **32 E8 sites, ALL inside
     dispatcher 0x14085f6a0 type-72 case**
     (@0x1408619b6, 0x1408619d5, 0x1408619fd,
     0x140861a3d, 0x140861a55, 0x140861aa2,
     0x140861aba, 0x140861b1b, 0x140861b29,
     0x140861b49, 0x140861b8e, 0x140861b9f,
     0x140861bb0, 0x140861bc8, 0x140861bdf,
     0x140861c03, 0x140861c1b, 0x140861c49,
     0x140861c73, 0x140861c8b, 0x140861cb9,
     0x140861ce8, 0x140861d11, 0x140861d33,
     0x140861d50, 0x140861d77, 0x140861dab,
     0x140861dd6, 0x140861df8, 0x140861e15,
     0x140861e33, 0x140861e53), 0 E9. So the type-72
     apply path reads the 0x90 wire elems (built by
     0x140852eb0 via 0x1408d4380 -- 2 E8 callers
     re-verified raw: @0x140220bda, @0x140853a88)
     through this getter to fill the world+0x18010
     grids. The s46 SYMBOLS-E caveat ("getter fragment
     ... callers not censused") is CLOSED; do not
     re-census. NOTE for the record: the earlier
     text-grep failure also means s46's "ledger"
     counts taken from e28_fulltext.txt greps should
     be trusted only where the pattern matched
     (the 0x1408d4380 count of 2 was correct by the
     raw scan this session).

- Proposed fixes: none applied (read-only; no patch proposed).
  Perf/bug notes for a human (no change without counts):
  (a) Wire-72 apply cost: 32 getter calls with divl each
      (@0x1408d4467) inside the type-72 case, plus full
      grid clears of both world+0x18010 slots (s45
      finding 6). On world load with thousands of tiles
      this is O(tiles x div) -- consistent with long
      load times; no change proposed without profiling.
  (b) The event+0x28 sibling ring zeroed but never
      filled in 0x140852eb0 means every wire-72 event
      carries an empty sibling list; if the receiver
      (type-72 case) expects sibling data, it reads
      empty -- but the receiver was decoded in s45 to
      build its own sibling list from the wire record,
      so no bug claimed. Recorded so nobody "fixes"
      the missing fill blindly.
  Standing proposals unchanged (s13 sea-floor copy, s17-20 dims
  clamp, s24/s25 list0 alloc count 4), all pending human review.

- Exact next steps for the following session:
  1. PARKED (do not re-census, needs Ghidra/dynamic worker):
     host+0x12200 drain, body+0x238 consumer, entry+0x178
     reader. hf+0xc8 CLOSED (s37/s38). body+0x510/+0x528
     lifecycle CLOSED (s40). Cell install path CLOSED (s41).
     Tile scatter/create chain CLOSED (s42). Overlap scan
     8e2570 CLOSED (s43+s44). Tile-grid wrappers + payload
     CLOSED (s45). Payload owner + codec tail CLOSED (s46).
     852eb0 remainder + factory table + getter census
     CLOSED (s47). Do not re-open without new evidence.
  2. G/A/B handoffs outstanding (s30/s33/s34/s39/s41)
     unchanged -- await responses. One new cross-lane note:
     the full 196-wire factory map (e47_factory_map.txt,
     RTTI-verified classes) is available to F/G for their
     event tables; E claims no names beyond 0x140228c00
     itself (F/G/J own it). Coordinate sea-floor fix (s13)
     with G unchanged.
  3. Still open: 49bb80 containers beyond decoded
     reset/clear fragments (B lane); definition+0x58 (B);
     dims clamp (s17-20) and list0 alloc (s24/25) pending
     human review; editor flag byte [[editor+0xe38]]
     writers (B lane, s32). Optional small E-lane
     follow-ups if wanted: decode delegate helpers
     0x1408f8c80-family (wire 54-61 event ctors, F lane
     overlap -- coordinate first); decode 0x14022cf40 /
     0x14022f470 builders used in 852eb0 tail.
     Restore PROGRESS-E sessions 1-12 if transcripts
     surface; keep appending (do not overwrite).

## 2026-12-09 16:16 UTC (session 48)

- What I looked at this session: FOCUS.md, ../GOAL.md, PROGRESS-E sessions
  13-47 (full arc re-read; FOCUS.md in-dir path stale -- live file is
  /root/stormworks-re/PROGRESS-E.md, sessions 13-47; in-dir sessions 1-12
  still missing), SYMBOLS-E (516 lines pre-session) / TYPES-E tails,
  REJECTED.txt (4 lines; E:383 0x140790f26 stale-fixed s29), CONFLICTS.md
  E-rows (852eb0/85f6a0 vs A/K/G/J left as-is; no rows for any s48 address),
  e47_factory_map.txt (196-wire map; delegate helpers showed "?" for all
  66 non-inline wires). Took both session-47 next-step-3 follow-ups:
  (a) delegate helpers 0x1408f8c80-family (wire 54-61 event ctors, F-lane
  overlap -- coordinated by naming only helper entry points, no F-owned
  slot0 serialize bodies re-named); (b) builders 0x14022cf40 / 0x14022f470
  used in 852eb0 tail. No Ghidra/REA per FOCUS; objdump + python/pefile
  (.pdata via PhysicsWorks/scripts/progress.py parse_pe, full-.text raw
  rel32 E8/E9 census, MSVC RTTI COL/TD parse with TD at COL+12) only.
  Binary SHA-256 re-verified
  d854d69835917fc538e1a47216679729d26550ac96f94fead69109d8480c86e0.
  New scratch in /root/stormworks-re/worker-E/: e48_scan.py/_out.txt
  (census), e48_8f8c80_region.txt (0x1408f8c80-0x1408fb000),
  e48_helpers.py/_out.txt (first parse, superseded -- see finding 1
  correction), e48_helpers2.py/_out.txt (authoritative .pdata-bounded
  parse), e48_dump.py, e48_22cf40.txt, e48_22f470.txt,
  e48_21f920_remove_vehicle_ctor.txt, e48_224270_ctor.txt,
  e48_224450_ctor.txt, e48_852eb0_22cf40caller.txt,
  e48_5ddc50_22cf40.txt, e48_852eb0_tail.txt.
  SYMBOLS-E/TYPES-E session-48 blocks appended (71 new lines, last
  line wins; every address verified containing()==self via parse_pe).

- Concrete findings:

  1. **FACTORY DELEGATE HELPERS FULLY MAPPED (66 helpers, CLOSES s47
     next step 3a tail + s46 next step 3a).** Every `?` in
     e47_factory_map.txt now resolved: alloc size, wire imm (@+8),
     vtable, slot0 serialize, RTTI class (TD-verified, COL sig=1,
     TD RVA at COL+12 -- the s46/s47-validated offset; COL+16 is the
     chd/member-offset field, not the TD). Full table in
     e48_helpers2_out.txt; SYMBOLS-E s48 lines carry one row per
     helper with address/alloc/imm/vt/slot0/class. Shape (verified
     dump e48_8f8c80_region.txt): alloc via 0x14095ca68(size), then
     EITHER inline init (movq $imm,0x8(%rax) + lea-vt + zero qwords
     + indirect slot0 `call *(%rax)`/`call *(%r8)`, majority) OR
     ctor-form (call ctor(obj) which sets imm+vt+zeroes, then
     indirect slot0 on ctor-returned rax). Two ctor-form helpers in
     the wire 54-61 band, both proven by .pdata-bounded slices
     (e48_helpers2.py -- the unbounded 80-line window in
     e48_helpers.py overran into the NEXT helper and misread
     wire55 as "alloc 0x68 imm 141 update_map_addon_zone" and
     wire58 as "alloc 0x80 imm 60 add_map_line"; both withdrawn,
     superseded by the bounded parse; ctor E8 census re-run at
     session end: 21f920 x2 (@0x1402295f1 factory wire43 stub,
     @0x14022cf6f builder), 224270 x2 (helper + @0x1405e1abc in
     5ddc50), 224450 x2 (helper + @0x14022faef in 22fac0) -- so
     the two ctors have one extra direct caller each beyond
     their helpers; SYMBOLS-E s48 ctor lines corrected to match):
     - wire55 helper 0x1408f8d40 (65B): alloc 0x68 @0x1408f8d4d,
       ctor-call 0x140224270 @0x1408f8d5f (ctor: imm 0x37 @+8
       @0x140224282, vt 0x140b02968 @0x1408f... @0x14022428c,
       TD .?AUc_server_to_client_event_add_map_vehicle@@,
       slot0 0x1402242f0, empty strings @+0x48/+0x58), slot0
       @0x1408f8d70. No inline imm/lea in helper body.
     - wire58 helper 0x1408f8e60 (65B): alloc 0x80 @0x1408f8e6d,
       ctor-call 0x140224450 @0x1408f8e7f (ctor: imm 0x3a @+8
       @0x140224462, vt 0x140b56328, TD
       .?AUc_server_to_client_event_add_map_object@@, slot0
       0x1402244e0, dword -1 @+0x48, empty strings @+0x58/+0x68,
       qword 0x3f800000 @+0x78), slot0 @0x1408f8e90.
     Census (e48_scan.py raw rel32): each of the 8 band helpers has
     exactly 1 E8 caller (its factory stub: wire54 @0x14022ad6f,
     wire55 @0x14022ad9f, wire56 @0x14022ae17, wire57 @0x14022ae5f,
     wire58 @0x14022ade7, wire59 @0x14022ae2f, wire60 @0x14022adff,
     wire61 @0x14022ae47), 0 E9, 0 qword refs. The remaining 58
     helpers follow the same sole-caller pattern (verified
     binary-wide at session end: full-.text E8 census over all
     66 helpers = exactly 1 site each, 0 exceptions; every
     wireimm == its wire number, every vt TD name matches the
     helper class; no anomalies beyond the two ctor-form
     cases). Slot0 note: many
     helpers share slot0 codecs (e.g. 0x14021de90 two-int32 for
     remove_map_vehicle/object/line, launch_animal, set_audio_mood;
     0x14021fde0 for place_bomb/extinguish/reload; 0x1402201c0 for
     offset_vehicle/object; 0x140227630/227a20 for net/sail syncs)
     -- helper names describe the EVENT made, slot0 shared-codec
     ownership stays with F (no E claim on slot0 bodies).
     E-lane band (wires 54-61, between damage 52/53 and tile-load
     62-72): 54 purchase_fuel_from_vehicle (0x40/0x36/vt
     0x140b53948/slot0 0x140224030), 55 add_map_vehicle (above),
     56 remove_map_vehicle (0x18/0x38/vt 0x140b72af8/slot0
     0x14021de90), 57 update_map_vehicle (0x30/0x39/vt
     0x140b809c0/slot0 0x140224840, +0x2c dword 0x3f800000),
     58 add_map_object (above), 59 remove_map_object (0x18/0x3b/vt
     0x140afab08/slot0 0x14021de90), 60 add_map_line (0x50/0x3c/vt
     0x140b8dbe0/slot0 0x140224710, +0x40 qword 0x3f800000 exp,
     +0x48 dword -1), 61 remove_map_line (0x18/0x3d/vt
     0x140ba4fc0/slot0 0x14021de90). Wires 62-72 inline cases
     (s47) unchanged; the 54-61 gap between the damage events and
     the tile-load family is now fully named.

  2. **CORRECTION to s47: ctor `0x14021f920` is `add_vehicle`, NOT
     `remove_vehicle`.** s47 factory-map note read the SECOND vtable
     lea in the wire43 case (@0x1402295e0) and labelled it
     remove_vehicle. Ctor body (214B .pdata, dump
     e48_21f920_remove_vehicle_ctor.txt): imm 0x2b @+8
     @0x14021f932, vt 0x140b62d30 @0x14021f93c, RTTI TD
     .?AUc_server_to_client_event_add_vehicle@@ (COL 0x140be1700
     sig=1, slot0 0x14021fa00). Doubles 0x3ff0000000000000 @+0x10/
     +0x38/+0x60/+0x88, ring-header zeroes +0x18..+0x80, empty
     strings @+0x90/+0xa0 via 0x14017b550, tail zeroes
     @+0xb0..+0xd8, ret obj (tail insn at 0x14021f9e0+ misaligned
     in the linear dump -- the 54-line file truncates mid-insn;
     body semantics above are from the aligned prefix, no claim
     on the truncated tail bytes). The wire43 factory case
     therefore constructs add_vehicle via this ctor (both wire43
     and wire44 JT entries share the case per s47 map: imm=44
     second-read was the anomaly -- ctor imm 0x2b=43 is
     authoritative; whether wire44 intentionally aliases the
     add_vehicle ctor is a factory-dispatch question for F, not
     claimed here). SYMBOLS-E s48 line records the corrected
     name (last line wins).

  3. **BUILDER `0x14022cf40` DECODED: `s2c_add_vehicle_make_and_push`.**
     458B .pdata (dump e48_22cf40.txt). Signature (rcx=out_ring
     r14, edx=id ebp, r8d=flag ebx, r9=vec4 rdi, stack args):
     alloc 0xe0 via 0x14095ca68 @0x14022cf62, ctor 0x14021f920
     @0x14022cf6f (the 0xe0 add_vehicle object, wire 0x2b),
     stores r8d @+0xcc @0x14022cf77, 32B copy r9->obj+0x10 (4x
     qword loop @0x14022cfa0-b5), string-copy blob [rsp+0x60]->
     obj+0x90 via 0x14017ca10+0x1409a1120 @0x14022cfc6-e2 (len
     @+0x98), qword triple [rsp+0x68]->obj+0xb0/+0xb8/+0xc0
     @0x14022cff5-00e, bytes @+0xd4/+0xd5/+0xd6 + dword @+0xd0
     from stack, string-copy [rsp+0x98]->obj+0xa0 (len @+0xa8),
     bytes @+0xd7/+0xd8, dword edx->@+0xc8 @0x14022d0a1, byte
     @+0xd9, ring-push obj ptr into out_ring (grow 0x1408e2260
     min32 @0x14022d0d0, div slot @0x14022d0ed). Census: 3 E8
     callers (raw scan): host-load loop @0x14085415a in 852eb0
     (rcx=[r10+0x18] where r10=[owner+0x108] outbound ring,
     edx=[rdi+8], r8d=[rdi+4], r9=lea rdi+0x10 -- per-vehicle
     add_vehicle events during world load; dump
     e48_852eb0_22cf40caller.txt), vehicle-create paths
     @0x1405dfb57/@0x1405dfc35 in 0x1405ddc50 (rcx=lea rsi+0x18,
     edx/r8d from [r13+8]/[r13+4] entry words; dump
     e48_5ddc50_22cf40.txt). ZERO E9/qword. E-lane relevance:
     this is the spawn-side twin of the wire72 map-data path --
     vehicle definitions are pushed as add_vehicle (0xe0)
     events at load; no voxel fields touched.

  4. **MAKER `0x14022f470` VERIFIED (F name retained, addendum
     appended).** 555B .pdata (dump e48_22f470.txt): alloc 0x38
     @0x14022f496, wire 0x88 @+8 @0x14022f4a3, vt 0x140b11278
     @0x14022f4ab (TD sync_creative_menu_settings), zeroes
     @+0x10/+0x18/+0x20/+0x28 + byte @+0x30, fills 33 bytes
     @+0x10..+0x30 from edx/r8b/r9b + stack args [rsp+0x60..
     +0x148] (stride-8 stack slots, each movzbl'd; +0x21/+0x22
     stores swapped @0x14022f58a/596 as F noted), ring-push
     (grow 0x1408e2260 min32 @0x14022f660, div @0x14022f67d).
     Census: 3 E8 callers: host loop @0x140855d73 in 852eb0
     (containing()==0x140852eb0 verified -- CORRECTS any
     "peer-drain 851de0" attribution: the loop head 0x140855aa0
     lies inside 852eb0's .pdata span, size 12131; dump
     e48_852eb0_tail.txt: 35 getter calls 0x140296940 gathering
     bytes at singleton offsets +0x4a..+0x53 chain
     @0x140855acc-c41, stack packing @0x140855c46-d6b with
     edx=[rax+0x32] @0x140855d6b, rcx=[rbp+0x20] peer ring,
     then call @0x140855d73, counter inc, loop-back jmp
     @0x140855d90 to 0x140855aa0), client cases @0x14085a588/
     @0x14085a74e in 855e20 (F-decoded s47). NO voxel/map fields
     in this event (settings byte blob only) -- recorded so the
     E lane does not re-open it as terrain data. Standing
     proposals unchanged.

  5. **Negative / housekeeping.** Zero qword (vtable-slot) refs to
     any of the 66 helpers / 22cf40 / 22f470 (raw scan; helpers are
     direct-call only, entered solely from their factory stubs).
     CONFLICTS.md has no rows for any s48 address (verified grep).
     REJECTED.txt E-lines unchanged (only the s27 inside-function
     line, corrected s29). One s48 SYMBOLS line initially carried
     an accidental word ("priority") -- fixed same-session before
     check-in (verified by grep after edit).

- Proposed fixes: none applied (read-only; no patch proposed).
  Perf/bug notes for a human (no change without counts):
  (a) Delegate-helper alloc-per-read: every factory read of a
      delegate wire allocs a fresh event object via 0x14095ca68
      and immediately runs slot0 (serialize into it). For the
      bulk initialisation wires this is the same alloc+push
      pattern as the inline cases (s47); no new cost claimed --
      recorded because the helper split means the alloc count
      is now countable per wire (66 delegate + ~130 inline).
  (b) The wire43/44 add_vehicle ctor alias (finding 2): if wire44
      is ever sent expecting remove_vehicle semantics, the
      receiver constructs add_vehicle (imm 0x2b) instead. No
      evidence wire44 is used on the wire (JT entry exists;
      sender side not decoded) -- flagged for F/human, no claim
      of a live bug.
  Standing proposals unchanged (s13 sea-floor copy, s17-20 dims
  clamp, s24/s25 list0 alloc count 4), all pending human review.

- Exact next steps for the following session:
  1. PARKED (do not re-census, needs Ghidra/dynamic worker):
     host+0x12200 drain, body+0x238 consumer, entry+0x178
     reader. hf+0xc8 CLOSED (s37/s38). body+0x510/+0x528
     lifecycle CLOSED (s40). Cell install path CLOSED (s41).
     Tile scatter/create chain CLOSED (s42). Overlap scan
     8e2570 CLOSED (s43+s44). Tile-grid wrappers + payload
     CLOSED (s45). Payload owner + codec tail CLOSED (s46).
     852eb0 remainder + factory table + getter census
     CLOSED (s47). Delegate helpers (66) + add_vehicle ctor
     correction + builders 22cf40/22f470 CLOSED (s48). Do not
     re-open without new evidence.
  2. G/A/B handoffs outstanding (s30/s33/s34/s39/s41)
     unchanged -- await responses. One new cross-lane note:
     the full delegate-helper table (e48_helpers2_out.txt,
     RTTI-verified) is available to F/G for their event tables;
     E claims helper entry points only (slot0 bodies stay F's).
     Coordinate sea-floor fix (s13) with G unchanged.
  3. Still open: 49bb80 containers beyond decoded reset/clear
     fragments (B lane); definition+0x58 (B); dims clamp (s17-20)
     and list0 alloc (s24/25) pending human review; editor flag
     byte [[editor+0xe38]] writers (B lane, s32). Optional small
     E-lane follow-ups if wanted: decode slot0 bodies for the
     E-band helpers (0x140224030 purchase_fuel, 0x1402242f0
     add_map_vehicle, 0x1402244e0 add_map_object, 0x140224710
     add_map_line, 0x140224840 update_map_vehicle) -- F-lane
     overlap, coordinate first; decode queue helpers 0x14022e240
     (tag69) / 0x14022fd80 (peer fan-out) / 0x14022b6e0 (type3)
     used in 852eb0 tail; census ctor 0x14021f920 E8 callers
     beyond factory wire43 + builder 22cf40 (raw scan, cheap).
     Restore PROGRESS-E sessions 1-12 if transcripts surface; keep
     appending (do not overwrite).

## 2026-12-09 16:19 UTC (session 49)

- What I looked at this session: FOCUS.md, ../GOAL.md, PROGRESS-E sessions
  47 tail + session 48 full (live file /root/stormworks-re/PROGRESS-E.md;
  in-dir PROGRESS-E.md still absent, sessions 1-12 still missing),
  SYMBOLS-E (589 lines pre-session), TYPES-E tail (1960 lines),
  REJECTED.txt (unchanged: B x2, E:383 stale s27 line long-fixed s29,
  K x1), CONFLICTS.md E-rows (852eb0/85f6a0 left as-is; 22b6e0 F-vs-G row
  verified, see finding 3), e47_factory_map.txt, e48 dumps
  (852eb0_tail, 22cf40, 22f470). Took session-48 next step 3's two
  remaining optional follow-ups: (a) queue helpers 0x14022e240 (tag69) /
  0x14022fd80 (peer fan-out) / 0x14022b6e0 (type3) used in the 852eb0
  tail; (b) census ctor 0x14021f920 E8 callers beyond factory wire43 +
  builder 22cf40. Also took (c) the s48 slot0-coordination note for the
  E-band wires 54-61 slot0 bodies (0x140224030 purchase_fuel,
  0x1402242f0 add_map_vehicle, 0x1402244e0 add_map_object,
  0x140224710 add_map_line, 0x140224840 update_map_vehicle) -- F-lane
  overlap coordinated by: claiming ONLY the 5 slot0 entry points with
  exchange-direction-agnostic names (`::exchange`), no F-owned dispatch
  bodies re-named, no claims on the receiving consumers. No Ghidra/REA
  per FOCUS; objdump + python/pefile (.pdata via PhysicsWorks/scripts/
  progress.py parse_pe + raw .pdata table scan, full-.text raw rel32
  E8/E9 census, MSVC RTTI COL/TD parse with TD at COL+12) only.
  Binary SHA-256 re-verified
  d854d69835917fc538e1a47216679729d26550ac96f94fead69109d8480c86e0.
  New scratch in /root/stormworks-re/worker-E/: e49_scan.py/_out.txt
  (census incl. containing() + .pdata-chunk neighbourhoods),
  e49_22e240.txt, e49_22fd80.txt, e49_22b6e0.txt, e49_22b6e0_full.txt,
  e49_224030_slot0.txt, e49_2242f0_slot0.txt, e49_2244e0_slot0.txt,
  e49_224710_addline.txt, e49_224840_updveh.txt.
  Caller-context dumps (inline objdump, not saved): 852eb0 tag69 loop
  @0x140853ef0-45, 852eb0 @0x140855149 peer-ring loop, 852eb0
  @0x1408559d5 chat enqueue, 0x140783450 second 22fd80 caller
  @0x140783600-82 (saved above as evidence in the SYMBOLS line).
  SYMBOLS-E/TYPES-E session-49 blocks appended (8 new SYMBOLS lines,
  597 total; every address verified containing()==self or documented
  as a vtable-slot leaf with no .pdata entry -- see finding 4).

- Concrete findings:

  1. **`0x14021f920` (add_vehicle ctor) census CLOSED: exactly 2 E8
     callers binary-wide, no others.** Raw full-.text rel32 scan
     (e49_scan.py): E8=2 @0x1402295f1 (factory wire43/44 case inside
     0x140228c00, encsize 10964) + @0x14022cf6f (builder 22cf40,
     encsize 458); 0 E9, 0 qword refs. Confirms the s48 claim
     verbatim (factory stub + builder are the only construction
     sites of the 0xe0 add_vehicle object; no third spawn path).

  2. **QUEUE HELPERS 22e240 / 22fd80 / 22b6e0 fully decoded (E-lane
     segments only; bodies retained under existing F/G names where
     they exist).**
     - `0x14022e240 queue_event_tag69_add_tile` (176B .pdata;
       dump e49_22e240.txt): alloc 0x20 @0x14022e268 via 0x14095ca68,
       wire qword 0x45 (69) @+8 @0x14022e275, vt 0x140ba3640
       @0x14022e27f (TD add_tile, slot0 0x140221180; E types line
       0x140ba3640 corrected -- was 0x140b3640 typo in walkthrough
       notes, actual lea target 0x140ba3640), zeroes @+0x10/+0x18,
       dword ebx->@+0x10 @0x14022e291, dword [rsp+0x4c]->@+0x14
       @0x14022e295-99, dil(r8b)->@+0x18 @0x14022e29d, ring-push
       into rcx container (grow 0x1408e2260 min0x20 @0x14022e2b9,
       div slot @0x14022e2d3). Census: 2 E8 (@0x140853f40 in 852eb0,
       @0x140579646 in 5794a0), 0 E9/qword. Callers pass the grid
       pair as a QWORD rdx (low dword edx) + stack dword, NOT two
       separate ints -- the s48 SYMBOLS-E line's "(rdx low)/(stack)"
       shorthand is rectified in the s49 addendum. 852eb0 caller
       verified at @0x140853ef0-f45: div ring (cap [rdi+rsi+0x60],
       off +0x64, tbl +0x58) -> holder rdx; gate [r13_owner+0xa0]==0
       @0x140853f0a; pair = [holder+0xc] @0x140853f14 -> [rbp+0x148]
       then rdx @0x140853f39, [holder+0x10] @0x140853f1d ->
       [rbp+0x14c] (the [rsp+0x4c] stack arg), byte [holder+0xcd]
       movzbl -> r8d @0x140853f31, rcx = [r13+0x108]+0x18
       @0x140853f26-2d (owner outbound ring). Tile-grid relevance:
       this is the per-tile add_tile notification emitted for
       freshly created tiles during host world build.
     - `0x14022fd80 s2c_add_local_research_make_and_push` (248B
       .pdata; dump e49_22fd80.txt): alloc 0x30 @0x14022fda6, wire
       qword 0x7d (125) @+8 @0x14022fdb3, vt 0x140b57778
       @0x14022fdbe (TD .?AUc_server_to_client_event_add_local_
       research@@ verified s49 via COL+12 read, COL 0x140bd14e8
       sig=1; slot0 0x140224ee0 per e48 table), zeroes
       @+0x10/+0x18/+0x20, empty-str16 init @+0x18 via 0x14017b550
       @0x14022fdd8, dword 0 @+0x28, stores ebx->@+0x10
       @0x14022fde2, edi->@+0x14 @0x14022fde6, str16 copy r9->@+0x18
       via 0x14017ca10/0x1409a1120 @0x14022fdf2-f07 (+len @+0x20 =
       [r9+8] @0x14022fe10), dword [rsp+0x70]->@+0x28 @0x14022fe18,
       ring-push (grow min0x20 @0x14022fe3d, div @0x14022fe57).
       Census: 2 E8 -- @0x140855149 in 852eb0 (loop head 0x140855110:
       div world ring cap [r15+0xcd738], off +0xcd73c, tbl +0xcd730;
       entry rdx; rcx=[r13+0x108]+0x18 @0x14085512d-34, r9=lea
       rdx+8 @0x140855138, stack dword [rdx+0x18] @0x14085513f,
       r8d=[rdx+4] @0x140855143, edx=[rdx] @0x140855147) and
       @0x140783661 in 0x140783450 (571B, NO existing name in any
       SYMBOLS file -- left unclaimed, recorded only as a caller
       fact: r13 container cap+0x1c8/off+0x1cc/tbl+0x1c0, rbx =
       ring entry, rcx=[rbx+0x108]+0x18 @0x140783645-4c, args off
       rsi ([rsi]->edx @0x14078365f, [rsi+4]->r8d @0x14078365b,
       lea rsi+8->r9 @0x140783657, [rsi+0x18]->stack @0x140783650),
       followed by 0x14022d250 fan-out @0x140783682 with edx/r8d
       from [rax+0xbbb28/+0xbbb2c] -- a second, non-replay sender
       of the same wire-125 event; 783450 decode is NOT claimed
       here). 0 E9/qword. E-band note: the host-load replay loop
       is the second 852eb0 sender loop (after the tile holders);
       event carries {i32,i32,str16,i32}, no voxel fields.
     - `0x14022b6e0 s2c_chat_message_make_and_enqueue` (313B
       .pdata; dumps e49_22b6e0.txt + e49_22b6e0_full.txt): alloc
       0x30 @0x14022b706, wire qword 1 @+8 @0x14022b713, vt
       0x140b4d678 @0x14022b71e (TD chat_message), empty-str16
       init @+0x10/+0x20 via 0x14017b550 @0x14022b735/747, str16
       copy r8->@+0x10 (+len @+0x18=[r8+8] @0x14022b775)
       @0x14022b754-775 then rdx->@+0x20 (+len @+0x28=[rdx+8]
       @0x14022b7a0) @0x14022b77f-7a0, ring-push (grow min0x20
       @0x14022b7c1), then FREES both source strbufs via
       0x1409b6ac0 @0x14022b7f0/801 (rcx=[rdi]/[rbx], zeroes
       [src+8]) -- a take-ownership enqueue, unlike 22fd80 which
       leaves its source string intact. Census: 13 E8 sites
       (240e80 kick @0x14024105f, 2410a0 ban @0x1402412cf, 241310
       admin @0x1402414b5, 241500 @0x140241753, 241790 @0x1402419be,
       241a00 @0x140241c8d, 32f0f0 lua broadcast @0x14032f2c8,
       59f180 announce x2, 5a03c0 lua_server_announce @0x1405a0713,
       7425a0 @0x140743387, 852eb0 @0x1408559d5, 855e20 @0x140856429),
       0 E9/qword. 852eb0 caller verified @0x140855981-d5: rdx =
       lea rbp-0x20 strbuf built by 0x14017b9a0 + reserve/copy of
       the 9-wide constant 0x140b19360 (0x1408559a4-dc4), rcx =
       lea rsi+0x18 (rsi=[owner+0x108] outbound), r8 = rbx with
       call @0x1408559d5; after the call the frame masks flags
       bits @0x1408559da-e3 and frees @0x1409b6ac0 -- consistent
       with rdx/r8 being owned by the callee. CONFLICTS row
       (F s2c_chat_message_make_and_enqueue vs G
       enqueue_server_chat_message) left to F/G adjudication;
       s49 SYMBOLS-E appends the F name as last-line-wins with the
       full 13-site census; no gameplay semantics beyond "chat
       broadcast enqueue" claimed. String-field ORDER (r8->_10,
       rdx->_20) recorded because the two names imply different
       sender/text directions.

  3. **E-BAND slot0 EXCHANGE BODIES (wires 54-61) DECODED -- all 5
     are bidirectional stream codecs, not constructors.** Common
     shape (verified in all 5 dumps): stream at rdx --
     [stream+0x08]=cursor ptr, [stream+0x10]=remaining i32,
     byte [stream+0x14]: 0=read (cursor->obj) else write
     (obj->cursor); every field move is guarded by remaining>=size
     and advances cursor/remaining only on success; 24B block =
     movups 16B + movsd 8B (4x f64 + 2x i32 layout, NOT a vec4);
     16B block = movups; str16 field via 0x1401889c0(stream, str).
     No allocations, no calls except 1889c0 (str16) -- pure field
     exchange. Per-body (payload = bytes consumed on the wire):
     - wire54 purchase_fuel_from_vehicle slot0 0x140224030
       (vt 0x140b53948, TD verified COL 0x140bc7f40 sig=1; dump
       e49_224030_slot0.txt): 6x guard-i32 @+0x10/+0x14/+0x18/
       +0x1c/+0x20/+0x24 (one per block, @0x140224030-162), then
       24B block @+0x28 guarded remaining>=0x18 (movups @0x140224171
       + movsd @0x140224179). Payload 44B.
     - wire55 add_map_vehicle slot0 0x1402242f0 (346B .pdata;
       vt 0x140b02968; dump e49_2242f0_slot0.txt): i32 @+0x10,
       24B @+0x18, 16B movups @+0x30, byte @+0x40 movzbl,
       bool-as-byte @+0x41: read path sete from ([obj+0x41]==1)
       then write cl as 1/0 (@0x1402243df-b8 -- a byte-to-bool
       normalize; wire byte value is canonicalized to 0/1 on
       read), str16 @+0x48 via 1889c0 @0x14022442f, tail-jmp
       str16 @+0x58 via 1889c0 @0x140224445.
     - wire58 add_map_object slot0 0x1402244e0 (558B .pdata;
       vt 0x140b56328; dump e49_2244e0_slot0.txt): i32 @+0x10,
       i32 @+0x14, 24B @+0x18, 24B @+0x30, i32 @+0x4c, i32 @+0x50,
       str16 @+0x58 (1889c0 @0x140224667), str16 @+0x68 (1889c0
       @0x140224673), i32 @+0x78 (ctor qword 0x3f800000 = f32
       bits 1.0f), i32 @+0x7c, i32 @+0x48 (ctor dword -1)
       exchanged LAST -- wire order is NOT offset order; the
       +0x48 field sits between two strings on the object but
       serializes after +0x7c. Consumers must use this order.
     - wire60 add_map_line slot0 0x140224710 (vt 0x140b8dbe0;
       dump e49_224710_addline.txt): 24B @+0x10, 24B @+0x28,
       i32 @+0x40 (ctor qword 0x3f800000), i32 @+0x44, i32 @+0x48
       (ctor dword -1) @0x140224815-28. Payload 60B.
     - wire57 update_map_vehicle slot0 0x140224840 (vt
       0x140b809c0; dump e49_224840_updveh.txt): i32 @+0x10,
       12B block @+0x14 (movsd 8B @0x140224887 + dword @+0x1c),
       16B block @+0x20 guarded remaining>=0x10 as a WHOLE
       (no per-field guard -- @0x1402248c0-8e1). Payload 36B.
     Census: all 5 have 0 E8 / 0 E9 direct callers and exactly 1
     qword ref each = their vtable slot (e49_scan_out.txt:
     224030->0x140b53948 fileoff 0xb52148, 2242f0->0x140b02968,
     2244e0->0x140b56328, 224710->0x140b8dbe0, 224840->0x140b809c0)
     -- reached only via `call *(%rax)` in their delegate helpers.
     Coordinate note for F: F owns the receiver dispatch
     (855e20 cases for wires 54-61); these names claim the slot0
     entry points only, `::exchange` suffix, direction-agnostic
     (read/write share the body; direction is stream+0x14).

  4. **Three E-band slot0s have NO .pdata entry (leaf bodies).**
     Raw .pdata table scan (e49): RVA 0x224030, 0x224710, 0x224840
     ABSENT; 0x2242f0 (346B) and 0x2244e0 (558B) present (shared
     unwind RVA 0xbf87f0). This explains the s48 "containing=None"
     gotcha for 224030/224710/224840: they are leaf functions whose
     .pdata rows the MSVC linker folded/omitted (the bodies are
     complete: first insn is a real prologue-less entry, ret at
     0x1402241aa / 0x14022483c / 0x1402248f2 respectively, followed
     by int3 padding to the next .pdata chunk start 0x1402241b0 /
     0x140224840(next func) / 0x140224900). SYMBOLS-E lines for the
     three orphans state "NO .pdata entry" explicitly so the
     check-in validator's containing() test is not re-litigated
     (address = vtable slot0 target = function entry even without
     a .pdata row; same precedent as slot0 0x140221180 add_tile
     claimed by E earlier). Boundaries: 224030 body
     0x140224030..0x1402241aa (ret) + int3 to 0x1402241b0 = 384B
     gap; 224710 0x140224710..0x14022483c + int3 to 0x140224840
     (next slot0) = 0x130 body; 224840 0x140224840..0x1402248f2 +
     int3 to 0x140224900 (next .pdata chunk) = 192B gap.
     No other worker claims these three addresses (grep across
     SYMBOLS-A..K: no rows).

  5. **Negative / housekeeping.** Zero qword (vtable-slot) refs to
     22e240 / 22fd80 / 22b6e0 / 21f920 (direct-call only). Zero
     E9 tails into any of the 9 targets. CONFLICTS.md has no rows
     for 22e240/22fd80/21f920/224xxx addresses (grep verified);
     the 22b6e0 F-vs-G row is the only live conflict in scope and
     is left to F/G (E appends the F name with full census as
     last-line-wins evidence; if the check-in picks G, E's body
     notes still stand). REJECTED.txt unchanged. One s49 SYMBOLS
     line for 22e240 initially carried the wrong vt hex
     (0x140b3640, copied from my walkthrough note) -- fixed before
     check-in by grep verification against the lea target
     0x140ba3640 in e49_22e240.txt (SYMBOLS-E vt_c_..._add_tile
     data line already carried 0x140ba3640 correctly).

- Proposed fixes: none applied (read-only; no patch proposed).
  Perf/bug notes for a human (no change without counts):
  (a) Exchange-codec guard pattern: every field block re-tests
      [stream+0x10] >= size and [stream+0x14] direction. For
      wire58 (two strings + seven numeric blocks) that is ~15
      predictable branches per event -- negligible vs the ring
      push/div; no cost claimed. Noted only because the three
      orphan bodies (224030/224710/224840) lack .pdata rows, so
      any crash-dump/stack-walk tooling will misattribute frames
      inside them to neighbouring functions (2241b0 / 2244e0 /
      224900) -- a diagnostics gap, not a runtime bug.
  (b) add_map_vehicle slot0 bool normalize (@0x1402243df-b8):
      the wire byte @+0x41 is canonicalized to 0/1 via sete on
      read. If a peer ever sends a nonzero non-1 byte, the
      receiver stores 0 (sete only fires on ==1) -- i.e. values
      2..255 become false. No evidence such bytes are sent (sender
      writes the object's own byte back); flagged for F/human, no
      claim of a live bug.
  Standing proposals unchanged (s13 sea-floor copy, s17-20 dims
  clamp, s24/s25 list0 alloc count 4), all pending human review.

- Exact next steps for the following session:
  1. PARKED (do not re-census, needs Ghidra/dynamic worker):
     host+0x12200 drain, body+0x238 consumer, entry+0x178
     reader. hf+0xc8 CLOSED (s37/s38). body+0x510/+0x528
     lifecycle CLOSED (s40). Cell install path CLOSED (s41).
     Tile scatter/create chain CLOSED (s42). Overlap scan
     8e2570 CLOSED (s43+s44). Tile-grid wrappers + payload
     CLOSED (s45). Payload owner + codec tail CLOSED (s46).
     852eb0 remainder + factory table + getter census
     CLOSED (s47). Delegate helpers (66) + add_vehicle ctor
     correction + builders 22cf40/22f470 CLOSED (s48). Ctor
     21f920 census + queue helpers 22e240/22fd80/22b6e0 + E-band
     slot0 exchange bodies (54/55/57/58/60) CLOSED (s49). Do not
     re-open without new evidence.
  2. G/A/B handoffs outstanding (s30/s33/s34/s39/s41)
     unchanged -- await responses. One new cross-lane note:
     0x140783450 (571B, second 22fd80 sender + 22d250 fan-out
     follower @0x140783682) is unclaimed by any worker; E
     records the caller fact only -- F/G/J may want it for the
     wire-125 origin story. Coordinate sea-floor fix (s13)
     with G unchanged.
  3. Still open: 49bb80 containers beyond decoded reset/clear
     fragments (B lane); definition+0x58 (B); dims clamp (s17-20)
     and list0 alloc (s24/25) pending human review; editor flag
     byte [[editor+0xe38]] writers (B lane, s32). Optional small
     E-lane follow-ups if wanted: decode slot0 0x140221180
     (add_tile exchange) + 0x140224ee0 (add_local_research
     exchange) to complete the 852eb0-sender codec set --
     F-lane overlap, coordinate first; decode queue helper
     0x14022d250 (fan-out after 22fd80 in 783450) if F wants it;
     census 22cf40/22f470 qword refs once more as a cheap
     sanity pass (raw scan, minutes). Restore PROGRESS-E
     sessions 1-12 if transcripts surface; keep appending
     (do not overwrite).

## 2026-12-09 16:21 UTC (session 50)

- What I looked at this session: FOCUS.md, ../GOAL.md, PROGRESS-E sessions
  47-49 full (live file /root/stormworks-re/PROGRESS-E.md; in-dir
  PROGRESS-E.md still absent, sessions 1-12 still missing),
  SYMBOLS-E (597 lines pre-session) / TYPES-E tails, REJECTED.txt
  (unchanged: B x2, E:383 stale s27 line long-fixed s29, K x1),
  CONFLICTS.md (E-rows: 852eb0/85f6a0 left as-is; the 22d250
  F-vs-E row settled this session, finding 3), PROGRESS-F session73
  + SYMBOLS-F/J rows for subtypes/research (coordination for the
  F-overlap items in s49 next step 3). Took all three session-49
  next-step-3 follow-ups: (a) slot0 0x140221180 (add_tile
  exchange) + 0x140224ee0 (add_local_research exchange) to
  complete the 852eb0-sender codec set; (b) queue helper
  0x14022d250 decided (F name adopted -- see finding 3); (c)
  census 22cf40/22f470 qword refs as a cheap sanity pass.
  Claiming discipline (s49 precedent kept): slot0 entry points
  only with `::exchange` names, no F-owned dispatch bodies
  re-named, no claims on receiving consumers. No Ghidra/REA per
  FOCUS; objdump + python/pefile (.pdata via PhysicsWorks/scripts/
  progress.py parse_pe, full-.text raw rel32 E8/E9 census, MSVC
  RTTI COL/TD parse with TD at COL+12) only. Binary SHA-256
  re-verified d854d69835917fc538e1a47216679729d26550ac96f94fead69109d8480c86e0.
  New scratch in /root/stormworks-re/worker-E/: e50_scan.py/_out.txt
  (census incl. containing() + RTTI + .pdata neighbourhoods),
  e50_221180.txt, e50_224ee0.txt, e50_22d250.txt, e50_783450.txt,
  e50_783450_tail.txt, e50_5794a0_22e240site.txt,
  e50_5794a0_full.txt. SYMBOLS-E/TYPES-E session-50 blocks
  appended (5 new SYMBOLS lines, 602 total; every address verified
  containing()==self or documented as a vtable-slot leaf with no
  .pdata entry -- see finding 1).

- Concrete findings:

  1. **ADD_TILE slot0 `0x140221180` DECODED: shared {i32,i32,bool}
     codec across 6 vtable classes (no .pdata entry).** Body
     0x140221180..0x140221248 (dump e50_221180.txt; prev .pdata
     chunk 0x1402210b0 ends 0x14022117e, next chunk 0x140221d90;
     int3 pad 0x140221249-4f; the NEXT body at 0x140221250 is a
     DIFFERENT 12B+16B codec -- do not merge). Exchange shape
     (stream at rdx: cursor [+0x08], remaining [+0x10], mode byte
     [+0x14] 0=read else write): i32 @+0x10 guarded remaining>=4
     @0x14022118d-a; i32 @+0x14 guarded >=4 @0x1402211c2-e4; bool
     byte @+0x18: object byte canonicalized via sete ([+0x18]==1)
     @0x1402211f1-f6, then read path stores (wire byte==1) @0x140221213-220
     (early ret @0x140221224), write path stores 0/1 and re-reads
     mode @0x140221238-246; short-stream read STILL normalizes the
     object byte from cl @0x14022123e-44, while a short-stream
     write leaves the object untouched (ret @0x140221248) --
     asymmetric short-stream handling, noted for F. Payload 9B.
     Census (e50_scan.py raw): 0 E8/E9 callers; **6 qword refs,
     all vtable slots sharing this one body** (COL sig=1,
     TD@COL+12 verified s50): 0x140ba3640
     c_server_to_client_event_add_tile (ours, wire 69),
     0x140b64af0 c_client_to_server_request_recover_character,
     0x140b65a90 set_animal_dragging, 0x140b74980
     c2s purchase_island, 0x140b77d20 recover_character,
     0x140b79e10 sync_fire_magnitude. The E name claims the
     add_tile class only; the other five classes are recorded so
     nobody "fixes" the sharing. No other worker claims
     0x140221180 (grep across SYMBOLS-A..K: only E vt line).
     SYMBOLS-E line states NO .pdata explicitly (same precedent
     as s49 orphans 224030/224710/224840).

  2. **ADD_LOCAL_RESEARCH slot0 `0x140224ee0` DECODED (171B .pdata,
     containing()==self).** Dump e50_224ee0.txt. Exchange:
     i32 @+0x10 guarded >=4 (short -> jb 0x140224f4b skips to the
     string, does NOT abort) @0x140224ef9-f17; i32 @+0x14 guarded
     >=4 @0x140224f23-42; str16 @+0x18 via 0x1401889c0 @0x140224f52;
     i32 @+0x28 guarded >=4 @0x140224f57-7c. Payload 4+4+str+4.
     Census: 0 E8/E9, sole qword = vt slot 0x140b57778 (TD
     add_local_research COL 0x140bd14e8 sig=1 re-verified s50,
     TD RVA @+12 = 0xce5880). Short-stream deviation from the
     s49 bodies recorded: a short first i32 continues into the
     string exchange, so a truncated stream desyncs field-wise
     rather than aborting whole-event.

  3. **22d250 DECIDED: F's `s2c_event_set_currency_make_and_push`
     adopted (CONFLICTS row settled).** Body dump e50_22d250.txt:
     alloc 0x18 @0x14022d26d, wire 0x62 @+8 @0x14022d27f, vt
     0x140b5e208 @0x14022d289, qword 0 @+0x10 then ebx(edx)->@+0x10
     @0x14022d297, edi(r8d)->@+0x14 @0x14022d29b, ring-push (grow
     0x1408e2260 min0x20 @0x14022d2bc, div @0x14022d2d6). TD
     evidence (s50 COL parse): COL 0x140be4c28 sig=1, TD@COL+12
     0x140cd64a0 ".?AUc_server_to_client_event_set_currency@@",
     slot0 0x14021fde0 (the shared two-int32 exchange codec, F
     lane). E's structural notes (alloc/vt/push) agree with F's;
     only the semantics (currency) were F's -- adopted, E's
     `queue_event_tag62_pair` superseded by last-line-wins.
     Full census (e50_scan.py, 9 E8 sites): 0x1405b17fa in
     0x1405b1640, @0x1405dfcda in 0x1405ddc50, @0x140783682 in
     0x140783450 (finding 4), @0x140784d2b in 0x140783f30,
     @0x14078556e in 0x140784e30 (F-decoded spawn-apply:
     rcx=[peer+0x108]+0x18, edx=[game+0xbbb28], r8d=[game+0xbbb2c]),
     @0x140788b2d in 0x140787fb0, @0x1408531e5 in 0x140852eb0,
     @0x1408575c3/@0x140857747 in 0x140855e20. 0 E9/qword.

  4. **HANDLER `0x140783450` DECODED: `apply_begin_research_request`
     (571B .pdata; sole E8 caller subtype-0x46 case @0x14085a9a8
     in dispatcher 0x140855e20, head 0x14085a997: rcx =
     [r15+0xce190]+0x38, rdx=rdi, r8=rsi).** This closes the s49
     "unclaimed caller" note: F labels subtype 0x46
     `begin_research` and records the head as gate-free
     (PROGRESS-F session73); J records 0x140783450 among the
     callers of registry-find-by-name 0x14046e640. E claims the
     handler entry only (receiver semantics stay F's). Body
     (dump e50_783450.txt): r12=rcx game-holder ([rcx]=game),
     r13=rdx peer container {buckets@+0x1c0, cap@+0x1c8, off@+0x1cc,
     size@+0x1d0}, mode=[r8+0x10]: ==1 -> def =
     0x14046e640(game+0xbb670, &[req+0x18]) @0x140783491; ==0 ->
     linear scan of ring game+0xbb6a0 {buckets, cap@+0xbb6a8,
     off@+0xbb6ac, size@+0xbb6b0} for [entry+0x44]==0 &&
     [entry]==[req+0x14] @0x1407834ba-e7; else/miss -> ret
     @0x1407834f3. Gates: def!=0, [def+0x48]==0 @0x140783526,
     [game+0xbb680]==0 @0x14078352b, [game+0xbbb2c]>=[def+0x3c]
     signed @0x140783533-3c. Alloc 0x28 record @0x14078353e:
     zero [+0/+8/+0x10], empty str16 @+8 (reserve 1 + memcpy NUL
     @0x140ae18ee), [+0x18]=0/+[+0x20]=0; PUSH into game+0xbb670
     ring @0x1407835c9 BEFORE fill (fill @0x1407835cd-f8:
     [+0]=[def+0x44], str16 copy def+8 -> rec+8 (+len @+0x10 =
     [def+0x10]), [+4]=[def], [rec+0x18]=0 again @0x140783603);
     [game+0xbbb2c]-=[def+0x3c] @0x14078360d. Per-peer fan-out:
     0x14022fd80(peer+0x108+0x18, edx=[rec], r8d=[rec+4],
     r9=&rec+8, stack=[rec+0x18]==0 always) @0x140783661, then
     0x14022d250(peer+0x108+0x18, [game+0xbbb28]=edx,
     [game+0xbbb2c]=r8d) @0x140783682. The [rec+0x18] stack arg
     is identically 0 at this site (written twice, never set
     nonzero in-body) -- recorded so nobody treats it as data.

  5. **SANITY CENSUSES CLOSED (s49 next-step-3 cheap pass).**
     22cf40: exactly 3 E8 (@0x1405dfb57/@0x1405dfc35 in
     0x1405ddc50, @0x14085415a in 0x140852eb0), 0 E9/qword --
     matches s48 verbatim. 22f470: exactly 3 E8 (@0x140855d73 in
     852eb0, @0x14085a588/@0x14085a74e in 855e20), 0 E9/qword --
     matches s48 verbatim. 5794a0 tile-notify caller re-verified
     in full (dump e50_5794a0_full.txt): entry-ensure prefix
     bounds @0x1405794b1-505, quadtree 0x1408e2770 @0x140579579,
     miss -> 0x140579670 @0x14057958e, append holder -> entry+0x58
     ring @0x1405795eb, [holder+4]=1 @0x1405795ef, notify loop
     @0x140579600-646: gate [peer+0xa0]==0 @0x140579620, rcx =
     [peer+0x108]+0x18 @0x140579629-63b, rdx packed
     ((uint64)[rsp+0x90]<<32)|[rsp+0x88] via shl $0x20/or
     @0x14057963f-643, r8d = movzbl [holder+0xcd] @0x140579633.
     Exactly 3 E8 callers binary-wide (all in 0x140589730),
     0 E9/qword. Negative: CONFLICTS.md has no rows for
     221180/224ee0/783450 (grep verified); REJECTED.txt unchanged.

- Proposed fixes: none applied (read-only; no patch proposed).
  Perf/bug notes for a human (no change without counts):
  (a) Shared-codec bool asymmetry (finding 1): on a short stream
      the read path still rewrites [+0x18] from the stale cl
      register value while the write path leaves the object
      alone. If a truncated add_tile (or any of the other 5
      classes sharing 221180) is ever fed to the receiver, the
      purchased flag silently takes the pre-call value's
      normalization instead of staying untouched -- field-wise
      desync, same family as the 224ee0 short-first-i32
      continuation (finding 2). No live-bug claim (no evidence
      truncated streams occur); flagged for F/human.
  (b) 783450 pushes the record into game+0xbb670 BEFORE filling
      its fields (@0x1407835c9 vs @0x1407835cd-f8). Any
      concurrent reader (or a re-entrant call between push and
      fill) sees a zeroed record. Single-threaded game-state
      tick makes this benign in practice; recorded because the
      push-before-fill order is unusual vs the fill-first
      builders elsewhere.
  Standing proposals unchanged (s13 sea-floor copy, s17-20 dims
  clamp, s24/s25 list0 alloc count 4), all pending human review.

- Exact next steps for the following session:
  1. PARKED (do not re-census, needs Ghidra/dynamic worker):
     host+0x12200 drain, body+0x238 consumer, entry+0x178
     reader. hf+0xc8 CLOSED (s37/s38). body+0x510/+0x528
     lifecycle CLOSED (s40). Cell install path CLOSED (s41).
     Tile scatter/create chain CLOSED (s42). Overlap scan
     8e2570 CLOSED (s43+s44). Tile-grid wrappers + payload
     CLOSED (s45). Payload owner + codec tail CLOSED (s46).
     852eb0 remainder + factory table + getter census
     CLOSED (s47). Delegate helpers (66) + add_vehicle ctor
     correction + builders 22cf40/22f470 CLOSED (s48). Ctor
     21f920 census + queue helpers 22e240/22fd80/22b6e0 + E-band
     slot0 exchange bodies (54/55/57/58/60) CLOSED (s49).
     852eb0-sender codec set completed (221180 shared codec +
     224ee0) + 22d250 decided (F set_currency) + handler
     783450 + sanity censuses CLOSED (s50). Do not re-open
     without new evidence.
  2. G/A/B handoffs outstanding (s30/s33/s34/s39/s41)
     unchanged -- await responses. Cross-lane notes: F's
     22d250 name adopted by E (CONFLICTS row should clear on
     next check-in); the 5 other classes sharing slot0 221180
     are named (finding 1) for F's event table; 783450's F
     begin_research label corroborated by E's mode/cost/fan-out
     decode (finding 4). Coordinate sea-floor fix (s13) with
     G unchanged.
  3. Still open: 49bb80 containers beyond decoded reset/clear
     fragments (B lane); definition+0x58 (B); dims clamp (s17-20)
     and list0 alloc (s24/25) pending human review; editor flag
     byte [[editor+0xe38]] writers (B lane, s32). Optional small
     E-lane follow-ups if wanted: decode the neighbouring
     slot0 bodies at 0x140221250 / 0x1402212d0 (the two codecs
     immediately after 221180 -- F-lane overlap, coordinate
     first); census maker 0x14022fe80 (used @0x14085aa1d next to
     783450's dispatcher case) if F wants its wire/stub pair;
     walk 783690 (614B, next .pdata chunk after 783450, 2 E8
     callers @0x14077a3e2/@0x1408647f0) if F wants that handler.
     Restore PROGRESS-E sessions 1-12 if transcripts surface;
     keep appending (do not overwrite).

## 2026-12-09 16:35 UTC (session 51)

- What I looked at this session: FOCUS.md, ../GOAL.md, PROGRESS-E sessions
  47-50, SYMBOLS-E/TYPES-E tails, CONFLICTS.md (E rows unchanged; no rows
  for any s51 address), REJECTED.txt (unchanged), and cross-checked
  SYMBOLS-F/J + PROGRESS-F/J for overlap before claiming anything
  (J already lists 0x140783690 @0x140783775 as a caller of his
  slot_array56_find_by_name -- corroborates, no conflict; no other
  worker claims 221250/2212d0/22fe80/22ff70/225020). Took all three
  session-50 next-step-3 follow-ups: (a) slot0 bodies 0x140221250 /
  0x1402212d0 immediately after add_tile 221180; (b) maker 0x14022fe80
  next to 783450's dispatcher case; (c) handler 0x140783690 (614B, next
  .pdata chunk after 783450). No Ghidra/REA per FOCUS; objdump +
  python/pefile (.pdata via PhysicsWorks/scripts/progress.py parse_pe,
  full-.text raw rel32 E8/E9 census, MSVC RTTI COL/TD parse with
  TD@COL+12 and name at TD+16) only. Binary SHA-256 re-verified
  d854d69835917fc538e1a47216679729d26550ac96f94fead69109d8480c86e0.
  New scratch in /root/stormworks-re/worker-E/: e51_scan.py/_out.txt,
  e51_scan2.py, e51_rtti.py, e51_221180_221d90.txt, e51_221250.txt,
  e51_2212d0.txt, e51_22fe80.txt, e51_22ff70.txt, e51_225020.txt,
  e51_783690.txt. SYMBOLS-E/TYPES-E session-51 blocks appended
  (6 new SYMBOLS lines, 610 total; every address verified
  containing()==self or documented as a vtable-slot leaf with no
  .pdata entry).

- Concrete findings:

  1. **SLOT0 0x140221250 DECODED: set_camera_position (wire 8), 12B+16B
     blocks, no .pdata entry.** Sole qword ref is its vtable slot at
     0x140b05c30 (COL 0x140bc92a8 sig=1, TD 0x140ce4090
     ".?AUc_server_to_client_event_set_camera_position@@" verified
     s51; name at TD+16). Body 0x140221250-0x1402212ce (dump
     e51_221250.txt): stream+0x14 mode, cursor +0x08, remaining
     +0x10. Block1 12B @+0x10: movsd @0x140221265 + dword @+0x18,
     guarded remaining>=0xc; block2 16B @+0x1c: movups guarded
     remaining>=0x10 (re-tested after block1 advance @0x14022129c).
     Same block shape as update_map_vehicle 224840 (s49) but
     different offsets; do not merge. Factory map (e47): wire 8
     imm=8 vt 0x140b05c30. No voxel fields.

  2. **SLOT0 0x1402212d0 DECODED: set_net_stats (wire 5), i32/u16/i32x6,
     no .pdata entry.** Sole qword ref vt 0x140b76530 (COL
     0x140bd8b40 sig=1, TD 0x140ccf410 set_net_stats verified s51).
     Body 0x1402212d0-0x14022146a (dump e51_2212d0.txt): i32 @+0x10
     >=4, u16 @+0x14 >=2 (movzwl @0x140221317), i32s @+0x18/@+0x1c/
     @+0x20/@+0x24/@+0x28/@+0x2c each >=4, mode re-read per field.
     Payload 30B. Wire 5 (e47 map). The NEXT body at 0x140221470 (u16
     @+0x28 first, 24B @+0x10) is a different codec -- not decoded,
     do not merge. No voxel fields.

  3. **MAKER 0x14022fe80 DECODED: set_inventory_item (wire 38/0x26).**
     237B .pdata. Alloc 0x38 @0x14022fea3, wire 0x26 @+8
     @0x14022feb0, vt 0x140b76548 (TD set_inventory_item COL
     0x140bde9a0 sig=1 verified s51). Stores: edx->@+0x10,
     r8d->@+0x14, 24B copy r9->@+0x18 (movups+movsd @0x14022fef1-fefe),
     dword [r9+0x18]->@+0x30, flag byte [rsp+0x60]->@+0x34, then
     ring-push (grow 0x1408e2260 max(2cap,0x20)). Pre-copy inits
     (dword 0xffffff00 @+0x24, byte 0xff @+0x28, dword 0 @+0x2c) are
     overwritten by the 24B copy -- dead, recorded so nobody
     "restores" them. 7 E8 callers (raw census): @0x140729fa8,
     @0x14078aa30/@0x14078aafe (paired with 22ff70, finding 4),
     @0x14078b4c7, @0x14078b771, @0x14085957e + @0x14085aa1d in
     855e20. At @0x14085aa1d (immediately after 783450's case in the
     same dispatcher): rcx=[[obj@+0x108]+0x18] peer queue, edx=
     [rsi+0x10], r8d=[rsi+0x14], r9=&[rsi+0x18] -- the apply-then-echo
     shape (receive request, apply, rebroadcast as wire 38).
     Slot0 exchange 0x140225020 (212B) decoded same session: i32/i32,
     str16 @+0x18 via 0x14021d3f0 (NOT 1889c0), bool byte @+0x34
     sete-normalized -- the maker's 24B vec is the str16 buffer.

  4. **SIBLING MAKER 0x14022ff70 DECODED: set_active_inventory_slot
     (wire 39/0x27).** 166B .pdata. Alloc 0x18, wire 0x27 @+8, vt
     0x140b5dc28 (TD set_active_inventory_slot verified s51, slot0
     0x14021fde0 shared two-int32 codec, F lane). edx->@+0x10,
     r8d->@+0x14, ring-push. 6 E8 callers: @0x1407410f7/@0x1407411d6
     in 0x14073c080, @0x14078aa49/@0x14078ab17 in 0x14078a7d0,
     @0x14078b78a, @0x14085ac82 in 855e20. Always paired AFTER 22fe80
     at the 78aa/78ab sites (active-slot follows item-set; same
     edx/r8d values) -- the pair is one inventory update split into
     two wire events.

  5. **HANDLER 0x140783690 DECODED: apply_inventory_item_request
     (614B).** Sole E8 callers (2): @0x14077a3e2 in 0x140779630 and
     @0x1408647f0 in dispatcher 0x14085f6a0 (wire-receive). Body
     (dump e51_783690.txt): game=[rcx]; binary-search ring
     game+0x6380 {buckets,cap@+0x6388,off@+0x638c,size@+0x6390} by
     [elem+0x98]==r8d (cltd/sar midpoint + divl cap @0x1407836f0-705);
     hit -> rbx=[elem+0x90]->[rbx] holder (nulls ret); item index
     r15d=r9d -> table 0x140cf5fe8+r9d*0xc8 -> entry rcx (null ret);
     J's slot_array56_find_by_name 0x1403252e0(entry, &[rsp+0x70]
     name) @0x140783775 (J lists this site, agrees); if changed:
     [rbx+0x4208]=entry, [rbx+0x4200]=game+0x1320, [rbx+0x4254]=
     [96B-elem+0x50] via divl [entry+0x28] ((slot*3)<<5 stride).
     Then r9d=[96B-elem+0x20]; stack flag byte [rsp+0x78] selects:
     !=0 -> float *= helpers 0x140290e40/0x140290c10 (rcx=rbx+0x41a0,
     rdx=rbx+0x1fc8); ==0 && r9d!=0 -> [rbx+0x4210]=( [rbx+0x4214]-4>1
     ? 0 : 3 ); ==0 && r9d==0 -> float helper with [rsp+0x20]=1.
     Tail (only if [rbx+0x4208]!=0 && [rbx+0x4210]!=0): node =
     0x1408cb640([game]+0xbb268), copies [rbx+0x4218/20/28] ->
     node[0/8/0x10], float [rbx+0x4230]*[entry+0x14]->node+0x18,
     squared->node+0x1c. Caller windows verified: @0x14077a3e2
     (rcx=rbx, r8d=[rsi+0x98], r9d=r15d, flag [rsp+0x28]=1, name
     [rsp+0x20]=&[rsp+0x70]); @0x1408647f0 (rdx=r15, r8d=[r12+0x10],
     r9d=[r12+0x14], floats [rax+0x2c/0x30], byte [rax+0x28]).
     Unclaimed args (rdx at first site, rcx setup at second) left
     unclaimed. E claims handler entry only; F/J own semantics.

- Proposed fixes: none applied (read-only; no patch proposed).
  Perf/bug notes for a human (no change without counts):
  (a) 783690's binary search + J's linear 56B-ring find run per
      inventory request; negligible. (b) The dead maker inits in
      22fe80 (+0x24/+0x28/+0x2c overwritten by the 24B copy) are
      harmless compiler residue; no fix. Standing proposals
  unchanged: s13 sea-floor copy, s17-20 dims clamp, s24/s25 list0
  alloc count 4 (all pending human review).

- Exact next steps for the following session:
  1. PARKED (do not re-census, needs Ghidra/dynamic worker):
     host+0x12200 drain, body+0x238 consumer, entry+0x178 reader.
     hf+0xc8 CLOSED (s37/s38). body+0x510/+0x528 lifecycle CLOSED
     (s40). Cell install path CLOSED (s41). Tile scatter/create
     chain CLOSED (s42). Overlap scan 8e2570 CLOSED (s43+s44).
     Tile-grid wrappers + payload CLOSED (s45). Payload owner +
     codec tail CLOSED (s46). 852eb0 remainder + factory table +
     getter census CLOSED (s47). Delegate helpers (66) + builders
     22cf40/22f470 CLOSED (s48). Ctor 21f920 + queue helpers +
     E-band slot0s CLOSED (s49). 852eb0-sender codec set + 22d250 +
     handler 783450 CLOSED (s50). Neighbouring slot0s 221250/2212d0
     + inventory makers 22fe80/22ff70/225020 + handler 783690
     CLOSED (s51). Do not re-open without new evidence.
  2. G/A/B/F handoffs outstanding (s30/s33/s34/s39/s41) unchanged --
     await responses. New s51 notes: wire 5 set_net_stats / wire 8
     set_camera_position slot0s named (F event table); wires
     38/39 inventory pair (22fe80+22ff70) decoded for F; 783690
     corroborates J's finder site. Coordinate sea-floor fix (s13)
     with G unchanged.
  3. Still open: 49bb80 containers beyond decoded reset/clear
     fragments (B lane); definition+0x58 (B); dims clamp (s17-20)
     and list0 alloc (s24/25) pending human review; editor flag
     byte [[editor+0xe38]] writers (B lane, s32). Optional small
     E-lane follow-ups if wanted: decode next slot0 body
     0x140221470 (after 2212d0 -- F-lane overlap, coordinate
     first); census makers for wires 5/8 (factory-inline, no
     delegate helper -- check 852eb0/855e20 for direct allocs);
     walk 0x140779630 (783690 caller-1 owner) if F/J want it.
     Restore PROGRESS-E sessions 1-12 if transcripts surface;
     keep appending (do not overwrite).

## 2026-12-09 16:55 UTC (session 52)

- What I looked at this session: FOCUS.md, ../GOAL.md, PROGRESS-E sessions
  47-51 (live file /root/stormworks-re/PROGRESS-E.md; in-dir PROGRESS-E.md
  still absent, sessions 1-12 still missing), SYMBOLS-E (610 lines
  pre-session) / TYPES-E tails, REJECTED.txt (unchanged: B x2, E:383
  stale s27 line long-fixed s29, K x1), CONFLICTS.md (no rows for
  221470/779630/b60168). Cross-checked SYMBOLS-F/G/I/J: no worker
  claims 0x140221470 or 0x140779630 (grep across SYMBOLS-A..K +
  PROGRESS-F/J/I -- only E's s51 notes mention 221470 as "next body,
  do not merge" and 779630 only inside E's own 783690 line). Took all
  three session-51 next-step-3 follow-ups: (a) slot0 body
  0x140221470 after set_net_stats 2212d0; (b) makers for wires 5/8
  (factory-inline check in 852eb0/855e20 + binary-wide); (c) walk
  0x140779630 (3573B, 783690 caller-1 owner). No Ghidra/REA per
  FOCUS; objdump + python/pefile (PhysicsWorks/scripts/progress.py
  parse_pe, full-.text raw rel32 E8/E9 census, RIP-relative disp32
  scan for vtable lea targets, MSVC RTTI COL/TD with TD@COL+12 and
  name at TD+16) only. Binary SHA-256 re-verified
  d854d69835917fc538e1a47216679729d26550ac96f94fead69109d8480c86e0.
  New scratch in /root/stormworks-re/worker-E/: e52_scan.py/_out.txt,
  e52_221470.txt, e52_779630_full.txt, e52_8644c3_ctx.txt,
  e52_86be40.txt. SYMBOLS-E/TYPES-E session-52 blocks appended
  (3 functions/data + 1 vtable data line -> 614 SYMBOLS lines; every
  address verified containing()==self or documented as a
  vtable-slot leaf with no .pdata entry).

- Concrete findings:

  1. **SLOT0 0x140221470 DECODED: set_peer_transform (wire 11),
     u16-first + 24B block + 2x i32, no .pdata entry.** Sole qword
     ref is its vtable slot at 0x140b4b478 (COL 0x140be7a68 sig=1,
     TD 0x140ce1e00 ".?AUc_server_to_client_event_set_peer_
     transform@@" verified s52; name at TD+16). Body
     0x140221470..0x14022155c (dump e52_221470.txt): stream+0x14
     mode, cursor +0x08, remaining +0x10. Fields in wire order:
     u16 @+0x28 FIRST guarded remaining>=2 @0x14022147c (movzwl
     @0x140221485, advances +2), then 24B block @+0x10 guarded
     >=0x18 (movups @0x1402214bb + movsd @+0x20 @0x1402214c3),
     then i32 @+0x2c >=4 @0x1402214fe, then i32 @+0x30 >=4
     @0x14022152a (tail re-tests remaining before mode dispatch
     @0x14022152f-548). Payload 2+24+4+4=34B. Wire order is NOT
     offset order (the +0x28 u16 serializes first) -- consumers
     must use this order. The NEXT bodies after 221470 in the
     same int3-padded run are DIFFERENT codecs, recorded s52 but
     NOT claimed (F-lane): 0x140221560 set_animation_state
     (vt 0x140b4c920, 3x u16 @+0x10/12/14 + 4 sete-bools @+0x16/
     17/18/19), 0x1402217b0 create_connection (vt 0x140b6eaf8,
     8x i32), 0x140221950 set_train_connector_state
     (vt 0x140b9b560), 0x140221b20 handle_force
     (vt 0x140bafc28), 0x140221c20 {i32,bool} SHARED codec
     across 5 vts (set_fire_lit 0x140b0d268, set_flare_lit
     0x140b0fa38, mod_file_download 0x140b1cc68,
     use_interactable 0x140b4acb0, teleport_vehicle
     0x140b5cc50 -- same sharing pattern as s50 add_tile
     221180), 0x140221cc0 respawn_character (vt 0x140ae9988).
     No voxel fields in 221470 itself.

  2. **WIRES 5/8/11 MAKERS ARE FACTORY-INLINE (no delegate
     helper); wire 11 also has a self-producer in fixed-step.**
     RIP-relative disp32 census (e52_scan.py): vt 0x140b05c30
     (set_camera_position, wire 8) has exactly ONE lea site
     binary-wide -- @0x140229eb1 in factory 0x140228c00 (inline
     alloc 0x30 @0x140229e92, wire imm 8 @+8 @0x140229ea6,
     vt store @0x140229eb5, r14-zero fills @+0x10/+0x18/+0x20,
     dword 0x3f800000 @+0x28 @0x140229ec4, jmp tail-out). No
     22xxxx-style maker exists for wire 8. Vt 0x140b76530
     (set_net_stats, wire 5) has TWO lea sites: the twin factory
     case @0x140229eef (alloc 0x30 @0x140229ed0, imm 5 @+8
     @0x140229ee4, zero fills incl. u16 @+0x14) AND the
     self-producer in game_state_fixed_step @0x14086be71
     (alloc 0x30 @0x14086be50 via 0x14095ca68, imm 5 @+8
     @0x14086be61, [obj+0x10]=[rax+0xce55c] @0x14086be88 where
     ebx=[rax+0xce55c] @0x14086be4a -- measured-FPS echo per
     I's session70/71 note, corroborated here: fields
     @+0x14=di,@+0x18=esi,@+0x1c=r14d,@+0x20=r15d,@+0x24=r12d,
     @+0x28=r13d,@+0x2c=[rbp-0x68], then grow 0x1408e2260
     @0x14086beca + hand-store ring push @0x14086bef0 into
     [rbp+0x40] = [r13+0x108]+0x18 peer queue; I's
     game+0xce2f0 consumer-ring analysis stands, dump
     e52_86be40.txt). Vt 0x140b4b478 (set_peer_transform,
     wire 11) likewise has TWO lea sites: factory
     @0x14022a0c6 (alloc 0x38 @0x14022a0a7, imm 0x0b @+8
     @0x14022a0bb, vt @0x14022a0ca, fills @+0x10/+0x18/+0x20/
     +0x28word/+0x2c) and a FOUND self-producer in the same
     fixed-step function @0x14086bfb0 (alloc 0x38 @0x14086bf92,
     imm 0xb @+8 @0x14086bfa3, zero fills @0x14086bfac-cb,
     payload from [r14] triples -> @+0x10/+0x18/+0x20
     @0x14086bfd4-e7, edi/esi -> @+0x2c/@+0x30 @0x14086bfeb-ef,
     bx -> u16@+0x28 @0x14086bfcf, ring push via grow
     0x1408e2260 @0x14086c016). NOTE: s51 TYPES-E guessed
     set_camera_position alloc 0x28; factory proves 0x30 with
     a non-wire dword 0x3f800000 @+0x28 -- corrected in the
     s52 TYPES block (the dword sits AFTER the 16B exchange
     block @+0x1c..+0x2b, at +0x2c; exchange never touches it).

  3. **HANDLER 0x140779630 DECODED: apply_use_inventory_
     interactable (3573B .pdata owner).** Sole E8 caller
     binary-wide @0x1408644c3 in dispatcher 0x14085f6a0
     (receive-case tail; dump e52_779630_full.txt). Caller
     setup @0x140864425-4c3: xmm [rax+0x4c/0x54]->[rbp+0x510]
     (stack arg), [r12+0x1c/0x24]->[rbp+0x160], rdx=&[r12+0x2c],
     r9=game+0xce600, r8=game+0xce5d0, rcx=[game+0xce190]+0x38
     @0x140864468-6f, stack: [rbp+0x510/0x518]->[rsp+0x58],
     byte[r12+0x48]->[rsp+0x50], [r12+0x28/18/14]->[rsp+40/30/28],
     u16[r12+0x10]->[rsp+0x20], rdx=r15 @0x1408644c0, call,
     jmp 0x14085f978. Body structure (all gates je->shared ret
     @0x14077a3fe unless noted):
     - Chain A: peer ring at arg2+0x1d8 {buf+0x1d8,cap+0x1e0,
       off+0x1e4,size+0x1e8} linear scan by [elem+0x80]==u16
       key, then [elem+0x98] @0x1407796b6; vehicle ring at
       [rcx]+0x4cb0 {buf+0x4cb0,cap+0x4cb8,off+0x4cbc,
       size+0x4cc0} by [elem+4]==idx @0x140779707; gates
       [elem+0x10]==5 @0x140779712, [body+0x10]>0, idx<cap
       @0x140779741-74a (divl [body+0x8]), byte[elem+0]==0
       @0x140779734. Then voxel lookup 0x1404aca40(body,
       voxel12 from [rbp+0xb8]) @0x14077977c (E-owned callee
       s-known), slot+0x170 vcall on [rdi] x2
       @0x14077979c/7ce (null-checked).
     - 28B-stride item table at [rsi+0x240/0x248]: byte
       [rsi+0x248] selects base 0 vs [rsi+0x240], idx*0x1c;
       byte [rbp+0xd0] gate @0x1407797f2; dword mode
       [0x24c+idx] must pass bitmask 0x410080 test (bt @0x140779814)
       and <=0x16; transform: mode 7->r12d=2 @0x140779855,
       0x10->r12d=1 @0x14077984d, 0x16->xmm6 from float table
       0x140ade798={0,1,2,4,8,16} [idx+0x254] @0x14077982f-84b.
     - Holder matrix: [r13+0x4098] block gate (0xd0 vs 0x108
       sub-offset by [rcx+0xe8]==0 @0x14077986e-880); three
       INLINED 12x-imul int3 transform computations
       (@0x1407798ff-970, @0x140779978-a05, @0x140779c02-c72)
       producing world triples [rsp+0x70/-0x40/-0x50]; calls
       0x1403b67d0 @0x1407798bf (returns rbx block),
       0x1403b68e0 @0x1407798f7.
     - Apply helpers: 0x140526ea0 @0x140779a4d (bool, je->ret),
       0x140523e60 @0x140779af6 -> [rax+0x8c]=[elem+0x254]
       @0x140779b0f; flag0 tail-local: stack block zeroes,
       0x14053c8d0 @0x140779b48 (rcx=rsi holder, edx=r10d,
       r8=&[rsp+0x70]) -- if byte[rsi+0x4d8]==0 goto shared
       tail 0x14077a353, else 0x140237540(rdx=[[r13+0x258]+0x98],
       r8d=r10d, r9=&[rsp+0x70]) @0x140779b9b + update_inventory_ui
       0x1406951a0(rcx=[rbp+0x98], r8=&[rsi+0x24c],
       edx=byte[rsi+0x248]?0:[rsi+0x240]) @0x140779bc0.
       F owns 0x1406951a0 body (SYMBOLS-F:159); E records the
       call shape only. Fallback (no [r13+0x4098]):
       0x1403b68e0 @0x140779bf4, 0x140527360 @0x140779cb6,
       0x14052b060 @0x140779cf6 (== -1 gate), 0x14052b230
       @0x140779d28 (also clears [rax+0x30]=0 @0x140779d34),
       0x140523330 @0x140779d83 -> [rax+0x7c]=1 @0x14077a103.
     - Sync-item-slot emits (x2 inlined builders): if
       byte[rsi+0x4d8]!=0 after 0x14053c8d0: alloc 0x38,
       wire 0x4c @+8, vt 0x140b60168 (TD
       c_client_to_server_request_sync_item_slot COL
       0x140bea268 sig=1 verified s52, slot0 0x140233940
       unwalked), fills id [[r13+0x258]+0x98]@+0x10,
       movups [rsp+0x70]->@+0x18, movsd [rbp-0x80]->@+0x28,
       [-0x78]->@+0x30 @0x14077a1d5-f7, enqueue
       logic_event_queue_push 0x140236ed0(rcx=&[r14+0x340])
       @0x14077a1fd, then 0x1406951a0 @0x14077a222. Dead-init
       prefix (zeroes + 0xffffff00@+0x24, 0xff@+0x28) at
       @0x14077a1b6-321 is overwritten by the fill -- same
       residue family as s51 set_inventory_item; second copy
       at @0x14077a2e2 (empty-holder path 0x14077a233.. via
       0x14052b230 @0x14077a256 + 0x14053c8d0 @0x14077a2bb)
       jmps into the shared fill @0x14077a1d5.
     - Shared tail @0x14077a334: item code r15d: byte[rbp+0xd0]
       !=0 -> r15d=[[rbp+0xc8]] @0x14077a356-360; ==0 && r12d==0
       -> 0x16, (r12d-1)==0 -> 0x10, ==1 -> 7, else 0
       @0x14077a33d-36a. Name build: str16 copy of ASCII
       "primary" (0x140b080e0, bytes verified s52) via
       0x14017ca10 + 0x1409a1120 @0x14077a370-3ac; float 1.0f
       (const 0x140bb434c bits 0x3f800000 verified) -> both
       [rsp+0x30] and [rsp+0x38] @0x14077a3b2-c0; byte 1 ->
       [rsp+0x28] @0x14077a3c6; &name -> [rsp+0x20]. Then
       apply_inventory_item_request 0x140783690(rcx=rbx holder,
       r8d=[rsi+0x98] @0x14077a3d8, r9d=r15d @0x14077a3d5)
       @0x14077a3e2 -- this COMPLETES s51's unclaimed rdx:
       783690's arg2 (rdx) at this site is [rsp+0x20]=&name
       @0x14077a3d0 (the stack-arg5 name J's finder consumes);
       s51's "rdx not visible" is now resolved. Frees name buf
       via 0x1409b6ac0 @0x14077a3f0. E claims handler entry
       only; F/J own receive semantics; callees
       140526ea0/140523e60/140527360/14052b060/14052b230/
       140523330/14053c8d0/140237540/1403b67d0/1403b68e0 have
       NO SYMBOLS rows in any worker file (verified s52) --
       left unclaimed for F/J.

  4. **Negative / housekeeping.** Zero qword refs to 779630
     itself (direct-call only). 221470 single qword = vt slot.
     No E9 tails into 221470/779630. CONFLICTS.md has no rows
     for 221470/779630/0x140b60168 (grep verified); overrides.txt
     untouched. REJECTED.txt unchanged. One s51 TYPES-E guess
     corrected this session (set_camera_position alloc 0x28 ->
     proven 0x30 factory @0x140229e92 with 0x3f800000 dword
     @+0x2c after the exchange blocks; s51 struct sketch
     superseded by s52 block).

- Proposed fixes: none applied (read-only; no patch proposed).
  Perf/bug notes for a human (no change without counts):
  (a) 779630 inlines the same 12x-imul int3 transform three
      times (@0x1407798ff, @0x140779978, @0x140779c02) plus two
      near-identical sync_item_slot alloc/fill blocks
      (@0x14077a18d and @0x14077a2dd converging at
      @0x14077a1d5). Compiler duplication, not a bug; noted
      because a future refactor there would touch 3 sites.
      (b) 779630's qword-truncated cmp at @0x1408644b5 reads
      u16[r12+0x10] into eax then stores word to [rsp+0x20]
      -- upper bytes of the stack slot are stale stack in
      779630's [rbp+0xa0] read (movzwl @0x140779673 zero-extends
      on consume, so benign). No live-bug claim.
  Standing proposals unchanged (s13 sea-floor copy, s17-20 dims
  clamp, s24/s25 list0 alloc count 4), all pending human review.

- Exact next steps for the following session:
  1. PARKED (do not re-census, needs Ghidra/dynamic worker):
     host+0x12200 drain, body+0x238 consumer, entry+0x178
     reader. hf+0xc8 CLOSED (s37/s38). body+0x510/+0x528
     lifecycle CLOSED (s40). Cell install path CLOSED (s41).
     Tile scatter/create chain CLOSED (s42). Overlap scan
     8e2570 CLOSED (s43+s44). Tile-grid wrappers + payload
     CLOSED (s45). Payload owner + codec tail CLOSED (s46).
     852eb0 remainder + factory table + getter census
     CLOSED (s47). Delegate helpers (66) + builders
     22cf40/22f470 CLOSED (s48). Ctor 21f920 + queue helpers +
     E-band slot0s CLOSED (s49). 852eb0-sender codec set + 22d250 +
     handler 783450 CLOSED (s50). Neighbouring slot0s 221250/2212d0
     + inventory makers 22fe80/22ff70/225020 + handler 783690
     CLOSED (s51). Slot0 221470 + wire5/8/11 factory-inline
     census + handler 779630 (+783690 rdx resolved) CLOSED (s52).
     Do not re-open without new evidence.
  2. G/A/B/F handoffs outstanding (s30/s33/s34/s39/s41) unchanged --
     await responses. New s52 notes for F: wire 11
     set_peer_transform slot0 named; wires 5/8/11 have NO delegate
     makers (factory-inline + fixed-step self-producers for 5/11 --
     I owns ce55c/ce2f0 consumer story); 779630's two 0x4c
     sync_item_slot emits + 783690 name-arg resolution recorded
     for F/J. Coordinate sea-floor fix (s13) with G unchanged.
  3. Still open: 49bb80 containers beyond decoded reset/clear
     fragments (B lane); definition+0x58 (B); dims clamp (s17-20)
     and list0 alloc (s24/25) pending human review; editor flag
     byte [[editor+0xe38]] writers (B lane, s32). Optional small
     E-lane follow-ups if wanted: decode the neighbouring slot0
     bodies recorded s52 (221560 set_animation_state / 2217b0
     create_connection / 221950 set_train_connector_state /
     221b20 handle_force / 221c20 shared {i32,bool} / 221cc0
     respawn_character -- F-lane overlap, coordinate first);
     decode sync_item_slot slot0 0x140233940 (emitted x2 in
     779630) if F wants it; walk 779630's unclaimed callees
     (140526ea0 / 140523e60 / 140527360 / 14052b060 / 14052b230 /
     140523330 / 14053c8d0 / 140237540) if F/J want them.
     Restore PROGRESS-E sessions 1-12 if transcripts surface;
     keep appending (do not overwrite).

## 2026-12-09 16:32 UTC (session 53)

- What I looked at this session: FOCUS.md, ../GOAL.md, PROGRESS-E sessions
  47-52 (live file /root/stormworks-re/PROGRESS-E.md; in-dir
  worker-E/PROGRESS-E.md still absent, sessions 1-12 still missing),
  SYMBOLS-E (614 lines pre-session) / TYPES-E tails, REJECTED.txt
  (unchanged: B x2, E:383 stale s27 line long-fixed s29, K x1),
  CONFLICTS.md (no rows for any s53 address; grep verified).
  Cross-checked SYMBOLS-A..K + PROGRESS-F/G/J: no worker claims
  0x140221560/2217b0/221950/221b20/221cc0/233940/22e7d0/22e8b0/
  237540 as entries (verified s53; F already owns 0x140221c20,
  see finding 3). Took all three session-52 next-step-3
  follow-ups: (a) neighbouring slot0 bodies recorded s52
  (221560/2217b0/221950/221b20/221c20/221cc0); (b) sync_item_slot
  slot0 0x140233940 (emitted x2 in 779630, x3 lea sites);
  (c) editor dims-control trace (s20 step 1, never finished:
  control feeding xmm1 at 0x1407f8de0 in 0x1407f6c10, B/G/J own
  that entry -- E claims behaviour only, no rename). Also
  decoded 779630's unclaimed callee 0x140237540 (s52 list).
  No Ghidra/REA per FOCUS; objdump + python/pefile
  (PhysicsWorks/scripts/progress.py parse_pe, full-.text raw
  rel32 E8/E9 census, RIP-relative disp32 scan for vtable lea
  targets, MSVC RTTI COL/TD parse with TD@COL+12 and name at
  TD+16, full-text store census over e28_fulltext.txt) only.
  Binary SHA-256 re-verified
  d854d69835917fc538e1a47216679729d26550ac96f94fead69109d8480c86e0.
  New scratch in /root/stormworks-re/worker-E/: e53_scan.py/
  _out.txt, e53_slot0s_a.txt, e53_slot0s_b.txt, e53_233940.txt,
  e53_22e7d0.txt, e53_22e8b0.txt, e53_86c060_ctx.txt,
  e53_8581c0_ctx.txt, e53_78a42b_ctx.txt, e53_7f6c10_full.txt,
  e53_80ef30.txt, e53_391530.txt, e53_7f79e0_ctx.txt.
  SYMBOLS-E/TYPES-E session-53 blocks appended (9 new SYMBOLS
  lines -> 624 total, plus TYPES supersession for sync_item_slot;
  every address verified containing()==self or documented as a
  vtable-slot leaf with no .pdata entry; deliberately NO
  SYMBOLS-E line for 0x140221c20 -- F owns it, finding 3).

- Concrete findings:

  1. **NEIGHBOURING SLOT0 RUN DECODED (all no-.pdata leaves, sole
     qword = vt slot, 0 E8/E9).** Stream shape throughout:
     stream+0x14==0 read else write, cursor +0x08, remaining
     +0x10.
     - 0x140221560 **set_animation_state (wire 12)**: u16 @+0x10
       >=2 (movzwl @0x140221577), u16 @+0x12 >=2 (@0x1402215b6),
       u16 @+0x14 >=2 (@0x1402215f2), then 4 bool bytes @+0x16/
       17/18/19 >=1 sete-normalized (@0x14022161e-27 etc.).
       Payload 10B, alloc 0x20 (factory @0x14022a0f9 imm 0xc;
       self-producer @0x14086c091 alloc 0x20 imm 0xc in
       fixed_step 0x14086a4c0: u16s from [obj+0x80/62/60] +
       flag bytes r14b/r15b/r12b/r13b -> @+0x16..19, ring-push
       via grow 0x1408e2260 @0x14086c0e1).
     - 0x1402217b0 **create_connection (wire 48)**: 8x i32
       @+0x10..@+0x2c, each >=4; last field re-tests remaining
       >=4 BEFORE mode dispatch @0x140221919. Payload 32B,
       alloc 0x30 (factory @0x140229fc9 imm 0x30; delegate maker
       0x14022e7d0 below; inline producers x7 in the 23,788B fn
       0x14054e930 @0x14054fad9/0764/0b3b/15ac/201a/315d/42fd --
       physics-connector lane, B owns bodies).
     - 0x140221950 **set_train_connector_state (wire 50)**:
       i32 @+0x10/14/18/1c, 24B block @+0x20 (movups+movsd
       @0x140221a3b/43) guarded >=0x18, 12B block @+0x38
       (movsd+dword @0x140221a8a/94) guarded >=0xc, bool byte
       @+0x44 >=1 sete-normalized @0x140221ac5-ca. Payload 53B,
       alloc 0x48 (factory @0x14022a035 imm 0x32; maker
       0x14022e8b0 below).
     - 0x140221b20 **handle_force (wire 51)**: i32 @+0x10,
       i32 @+0x14, 12B block @+0x18 guarded >=0xc, 12B block
       @+0x24 guarded >=0xc (re-tested @0x140221bd6). Payload
       32B, alloc 0x30 (factory @0x14022a080 imm 0x33; inline
       producers x3 in 0x140760950 @0x140761392/1795/1c25, alloc
       0x30 imm 0x33, fields ebx/edi + 6x movss xmm9/7/6/14/11/10
       -> @+0x18..2f, ring-push @0x1407613f1 -- force/torque
       shape; B owns physics sampling).
     - 0x140221cc0 **respawn_character (wire 99)**: u16 @+0x10
       FIRST >=2 (movzwl @0x140221cd5), then 24B block @+0x18
       (movups+movsd @0x140221d0b/13) guarded remaining>=0x18
       checked once @0x140221cfc. Payload 26B, alloc 0x30
       (factory @0x14022a44d imm 0x63; inline producer
       @0x14078a428 in handler 0x14078a0d0: [obj+0x10]=r13w,
       movsd xmm9/xmm8/xmm7 -> @+0x18/20/28, ring-push into
       [[obj+0x108]+0x18] peer queue @0x14078a473). Wire order
       u16-first like s52 set_peer_transform; do not merge.
     No voxel fields in any of the five.

  2. **DELEGATE MAKERS 0x14022e7d0 (wire 48) + 0x14022e8b0
     (wire 50) DECODED; both ring-push via grow 0x1408e2260.**
     22e7d0 (220B): alloc 0x30 @0x14022e7ee, wire 0x30 @+8
     @0x14022e800, vt 0x140b6eaf8 @0x14022e80a. Stores:
     edx->@+0x10, 12B vec r8->[+0x14..] (movsd+dword
     @0x14022e828/32), r9d->@+0x20, 12B stack vec->[+0x24..]
     (@0x14022e842/4c), ring-push @0x14022e871/891. E8 x3 all
     in dispatcher 0x140855e20 (@0x1408581f9/32a/3e3, dump
     e53_8581c0_ctx.txt): rcx=lea [peer+0x18], edx=[phys+0x178],
     r8=&12B temp from [conn+0x18/20], r9d=[other+0x178],
     stack=&12B temp. Connector-attach pairs (bodies via
     0x1408b0b80 + vcall *0x128/*0xf8/*0x1a8; B lane).
     22e8b0 (267B): alloc 0x48 @0x14022e8ce, wire 0x32 @+8
     @0x14022e8e0, vt 0x140b9b560 @0x14022e8ea. Stores:
     edx->@+0x10, 12B r8->[+0x14..] (@0x14022e918/22), 24B
     qword triple r9->[+0x20/28/30] (@0x14022e92c-3c), triple
     [stack ptr +0/4/8]->@+0x38/3c/40 (@0x14022e940-59), flag
     byte->[+0x44] (@0x14022e959), ring-push @0x14022e980/99d.
     E8 x7: @0x1404c985e/048/147/545/647/887 in 0x1404c9210 +
     @0x140858271 in 855e20 (rcx=[peer+0x108]+0x18,
     edx=[phys+0x178], r8=&[phys+0x18], r9=&[phys+0x158],
     stack0=&[phys+0x170], byte 1). body+0x178 id chain is
     B/physics; E records shapes only.

  3. **SHARED BODY 0x140221c20 CORROBORATED (F-owned, no E line).**
     Body (dump e53_slot0s_b.txt): i32 @+0x10 >=4 @0x140221c2d,
     bool byte @+0x14 >=1 sete-normalized @0x140221c5c-61.
     Payload 5B. Five qword refs, all vt slots (COL sig=1
     TD-verified s53): set_fire_lit 0x140b0d268 (factory
     @0x14022a33f imm 0x52=82, alloc 0x18), set_flare_lit
     0x140b0fa38 (@0x14022a300 imm 0x51=81), mod_file_download
     0x140b1cc68 (factory 0x14023d1b4 imm 0xf=15, F entry),
     use_interactable 0x140b4acb0 (factory 0x14023509a),
     teleport_vehicle 0x140b5cc50 (factory 0x140235cda).
     F's SYMBOLS-F 0x140221c20 line (mod_file_download
     serialize) stands; E agrees structurally and deliberately
     appends no competing line (last-line-wins would flip a
     correct F name to a shared-codec name). TYPES-E records
     the shared shape only.

  4. **SYNC_ITEM_SLOT SLOT0 0x140233940 DECODED + MAKER
     0x140237540 (s52 unclaimed callee now claimed).** Slot0
     (no .pdata, next chunk @0x1402339b0): i32 @+0x10 >=4
     @0x14023394c (jb -> str16 tail @0x1402339a2), i32 @+0x14
     >=4 @0x140233978 (jb -> tail), tail-jmp str16 @+0x18 via
     0x14021d3f0 @0x1402339a6 (lea 0x18(r8),rcx). Payload
     4+4+str16, wire 76, alloc 0x38 (factory inline
     @0x14023621f imm 0x4c in 0x140234dd0; 9 RIP lea sites:
     factory + makers + 779630 x3 @0x140779e0e/77a1af/77a2ff).
     CORRECTS s52 TYPES guess: the 24B vec @+0x18 IS the str16
     buffer (+len @+0x20, cap incl. @+0x24..2f); the s52
     `float vecf_28` reading was str16-cap bytes, not a float
     field. [obj+0x30] dword (maker [r9+0x18]) is NOT exchanged
     by slot0. Maker 237540 (154B): alloc 0x38 @0x14023755f,
     wire 0x4c @+8 @0x140237571, vt 0x140b60168 @0x14023757b;
     dead-init family (@0x140237585-9e) then edx->@+0x10
     @0x1402375a1, r8d->@+0x14 @0x1402375a4, 24B copy
     r9->@+0x18/@+0x28 @0x1402375a7-b3, [r9+0x18]->@+0x30
     @0x1402375bb; tail-jmp logic_event_queue_push
     0x140236ed0 @0x1402375d5. E8 x3: @0x14076bc61/@0x14076cffb
     in 0x14076add0 + @0x140779b9b in 779630 (s52 site, now
     explained). Remaining 779630 callees from s52 list
     (140526ea0/140523e60/140527360/14052b060/14052b230/
     140523330/14053c8d0/1403b67d0/1403b68e0) still unclaimed --
     left for F/J.

  5. **EDITOR DIMS TRACE COMPLETED (s20 step 1) -- s19 wording
     CORRECTED; no upstream clamp found anywhere.** The s19
     spot-check said "editor writes dims via movups %xmm1,
     0x40(%rax) @0x1407f8de0 with no clamp" -- the store is real
     but xmm1 there is NOT dims: full 16,584B dump
     e53_7f6c10_full.txt shows @0x1407f8dd9 loads xmm1 from
     editor+0x14b0 (rsi = editor this) and @0x1407f8de0 stores
     it to new-comp+0x40, with xmm0 from editor+0x14a0 ->
     comp+0x30 @0x1407f8dce-d5 and dword editor+0x14c0 ->
     comp+0x50 @0x1407f8de4-ea (comp from factory 0x1404605a0
     @0x1407f8dc6, kind [src+0x147c]). The +0x14a0/+0x14b0 block
     is a 3x3 int placement basis (rows at +0x14a0/+0x14b0,
     third int via dword +0x14c0), consumed as basis by the
     sibling placement helper 0x14080ef30 (editor+0x14a0/14b0/
     14c0 + flag byte [rsi+0x40] sign logic @0x14080f16b-49f,
     dump e53_80ef30.txt) -- not as grid dims. Full-text store
     census (e28_fulltext.txt): NO store bounds editor+0x14a0/
     14b0/14c0 in editor range (only %rbp frame stores
     @0x1407e9618/61f/62d from constant xmm loads, plus
     unrelated %rsi sites binary-wide); the block is copied
     verbatim, so any UI bound (if any) lives upstream of the
     copy and was not found statically. The actual dims path
     in this case is @0x1407f8e0d-e2a: lea comp+0x148 (rcx),
     lea editor+0x3b8 (r8), lea editor+0x1588 (rdx), call
     microprocessor_definition_link_and_build 0x140391530
     @0x1407f8e22 (J name), then refresh 0x140394eb0
     @0x1407f8e2a. Dump e53_391530.txt: 391530 re-inits via
     0x14038ffb0, builds a mode-5 named-exchange ctx on stack,
     and calls generic exchange 0x14090cee0 twice (@0x1403915ae
     /5fa) -- NO dims comparison in the body (only mode/empty
     gates). Refresh 394eb0 likewise never touches +0x40/+0x44
     (s19). Editor+0x1588 is an exchange-ctx object (lea
     @0x1407f7aa7 passed as r8 to 80ef30; writer census for
     +0x1588 finds only unrelated inline-field stores -- the
     ctx is filled indirectly). CONCLUSION: s20 step 1's
     question ("can the editor UI produce dims >32?") remains
     statically undecidable from the copy site (no bound
     visible there, writer indirect), BUT the clamp proposal
     is unchanged and now stronger: neither the editor copy,
     nor 391530's exchange wrapper, nor refresh validates
     dims. Standing proposal (s17-20) stands as written;
     downgrade-to-defensive is NOT warranted on this evidence.

- Proposed fixes: none applied (read-only; no patch proposed).
  Perf/bug notes for a human (no change without counts):
  (a) The s52/s53 slot0 family shares the short-stream
      discipline (read still normalizes bools, write leaves
      fields untouched) -- no new bug shape; noted so nobody
      "fixes" the asymmetry. (b) 779630 now has its 237540
      leg explained; remaining callees unclaimed (finding 4).
  Standing proposals unchanged (s13 sea-floor copy, s17-20 dims
  clamp, s24/s25 list0 alloc count 4), all pending human review.

- Exact next steps for the following session:
  1. PARKED (do not re-census, needs Ghidra/dynamic worker):
     host+0x12200 drain, body+0x238 consumer, entry+0x178
     reader. hf+0xc8 CLOSED (s37/s38). body+0x510/+0x528
     lifecycle CLOSED (s40). Cell install path CLOSED (s41).
     Tile scatter/create chain CLOSED (s42). Overlap scan
     8e2570 CLOSED (s43+s44). Tile-grid wrappers + payload
     CLOSED (s45). Payload owner + codec tail CLOSED (s46).
     852eb0 remainder + factory table + getter census
     CLOSED (s47). Delegate helpers (66) + builders
     22cf40/22f470 CLOSED (s48). Ctor 21f920 + queue helpers +
     E-band slot0s CLOSED (s49). 852eb0-sender codec set + 22d250 +
     handler 783450 CLOSED (s50). Neighbouring slot0s 221250/2212d0
     + inventory makers 22fe80/22ff70/225020 + handler 783690
     CLOSED (s51). Slot0 221470 + wire5/8/11 factory-inline
     census + handler 779630 (+783690 rdx resolved) CLOSED (s52).
     Neighbouring slot0 run 221560/2217b0/221950/221b20/221cc0 +
     shared 221c20 corroboration + sync_item_slot 233940 +
     makers 22e7d0/22e8b0/237540 + editor dims trace (s20 step 1,
     s19 wording corrected) CLOSED (s53). Do not re-open without
     new evidence.
  2. G/A/B/F handoffs outstanding (s30/s33/s34/s39/s41) unchanged --
     await responses. New s53 notes: wires 12/48/50/51/99 slot0s
     named + makers 22e7d0/22e8b0 decoded (F event table; physics
     bodies in 54e930/760950/4c9210 are B lane); 221c20 shared
     codec corroborated, F entry retained (no E line -- do not
     flip); 237540 maker closes 779630's sync leg (F/J own
     remaining callees); editor dims: no clamp in copy site,
     391530, or refresh (s19 xmm1=dims wording retracted here;
     basis-block identity recorded in TYPES-E s53). Coordinate
     sea-floor fix (s13) with G unchanged.
  3. Still open: 49bb80 containers beyond decoded reset/clear
     fragments (B lane); definition+0x58 (B); dims clamp (s17-20)
     and list0 alloc (s24/25) pending human review; editor flag
     byte [[editor+0xe38]] writers (B lane, s32). Optional small
     E-lane follow-ups if wanted: walk 779630's remaining
     unclaimed callees (140526ea0 / 140523e60 / 140527360 /
     14052b060 / 14052b230 / 140523330 / 14053c8d0 / 1403b67d0 /
     1403b68e0) if F/J want them; decode inline producers in
     0x14054e930 (wire 48 x7) / 0x140760950 (wire 51 x3) if B
     wants connector/force sampling shapes; trace editor+0x1588
     ctx writers (needs Ghidra field-xref -- B lane better placed).
     Restore PROGRESS-E sessions 1-12 if transcripts surface;
     keep appending (do not overwrite).

## 2026-12-09 16:36 UTC (session 54)

- What I looked at this session: FOCUS.md, ../GOAL.md, PROGRESS-E sessions
  47-53 (live file /root/stormworks-re/PROGRESS-E.md; in-dir
  worker-E/PROGRESS-E.md still absent, sessions 1-12 still missing),
  SYMBOLS-E (624 lines pre-session) / TYPES-E tails, REJECTED.txt
  (unchanged: B x2, E:383 stale s27 line long-fixed s29, K x1),
  CONFLICTS.md (no rows for any s54 address; grep verified).
  Cross-checked SYMBOLS-A..K + PROGRESS-F/G/J/B: no worker claims
  0x140526ea0/523e60/527360/52b060/52b230/523330/53c8d0/3b67d0/3b68e0
  as entries (verified s54; F only mentions 52b230 as a call arg at
  0x1408673e3 in its 85f6a0 r14-case census, PROGRESS-F line ~1195;
  G owns 0x14054bb20 tick_all_vehicle_components, sole caller of
  54e930 -- behaviour only, no rename). Took all three session-53
  next-step-3 follow-ups: (a) 779630's remaining unclaimed callees
  (140526ea0/140523e60/140527360/14052b060/14052b230/140523330/
  14053c8d0/1403b67d0/1403b68e0); (b) inline producers in
  0x14054e930 (wire 48 x7) / 0x140760950 (wire 51 x3) -- shapes only,
  bodies are B/physics lane; (c) editor+0x1588 ctx writers: NOT
  taken (needs Ghidra field-xref, B better placed; recorded as
  parked below). No Ghidra/REA per FOCUS; objdump + python/pefile
  (PhysicsWorks/scripts/progress.py parse_pe, full-.text raw rel32
  E8/E9 census, qword scan, .pdata containing check) only.
  Binary SHA-256 re-verified
  d854d69835917fc538e1a47216679729d26550ac96f94fead69109d8480c86e0.
  New scratch in /root/stormworks-re/worker-E/: e54_scan.py/_out.txt,
  e54_526ea0.txt, e54_523e60.txt, e54_527360.txt, e54_52b060.txt,
  e54_52b230.txt, e54_523330.txt, e54_53c8d0.txt, e54_3b67d0.txt,
  e54_3b68e0.txt, e54_779630_a4d.txt (+_ctx.txt), e54_54e930_p1.txt,
  e54_760950_full.txt, e54_54bb20_head.txt, e54_75fc60_head.txt.
  SYMBOLS-E/TYPES-E session-54 blocks appended (9 new SYMBOLS
  lines + 1 header -> 634 total; every address containing()==self verified;
  deliberately NO SYMBOLS-E lines for 0x14054e930 / 0x140760950 /
  0x14052b130 -- G/B lane bodies + sibling recorded in TYPES only).

- Concrete findings:

  1. **3b67d0/3b68e0 GRID HELPERS (E-lane core).** 3b67d0 (269B,
     dump e54_3b67d0.txt): loops i<[grid+0x128], vcall slot vt+0x3b8
     get_voxel(i) @0x1403b6808, skips null [v+0x18] (@0x1403b6813),
     int3 multiply-add of voxel ints [v+0x20/+0x24/+0x28] by grid
     matrix [0x30..0x50] (9 terms @0x1403b682f-80) + trans
     [0x18/+0x1c/+0x20], exact-match vs target int3 [rsi+0/+4/+8]
     (@0x1403b6884/8f/9a); hit -> tail-jmp get_voxel(i) @0x1403b68d6,
     exhaust -> 0 @0x1403b68ad. E8 x20. 3b68e0 (196B, dump
     e54_3b68e0.txt): same loop/vcall, cvtsi2ssl floats
     @0x1403b693d-54, squared-dist vs target, best-tracked vs
     FLT_MAX 0x140bb4e4c (@0x1403b68fb) -> nearest voxel ptr or 0.
     E8 x7. Perf note (no counts claimed): 3b68e0 is a full linear
     scan with 2 vcalls/voxel per call; 3b67d0 same but exact-match
     (no early neighbour shortcut). TYPES-E records grid/voxel
     layouts.

  2. **52b060 RING FIND + SIBLING 52b130.** 52b060 (198B): ring
     {buf@+8, cap@+0x10, head@+0x14, count@+0x18}; count==0 -> -1
     (@0x14052b07a); idx=(head+i)%cap (div @0x14052b095); MATCH-A
     [e+0xe8]==body && [e+0xd8/dc/e0]==voxel12, MATCH-B
     [e+0x120]==body && [e+0x110/114/118]==voxel12; return i else
     -1. E8 x7 (526ea0, 527360, 751d70 x2, 779630 x2, 78c7a0).
     Sibling 0x14052b130 (241B .pdata, dumps in e54_52b060.txt
     tail): same ring, 5-arg paired find adding
     [e+0xd0]==r14d && [e+0x108]==esi(r8d) && [e+0xd4]==r9d &&
     [e+0x10c]==ebp(stack [rsp+0x40]) plus both voxel12s -- NOT
     claimed this session (no caller census taken; TYPES-E records
     shape so F/B can name it).

  3. **52b230 RING ERASE-BY-BODY.** 52b230 (318B): searches ring-A
     @+0x08 then ring-B @+0x20 for elem==body r9 (identity @
     0x14052b27b/2bb); on hit calls 0x14052ebf0(elem, keep_rdx /
     keep2_r8) (@0x14052b2d4/2fc), frees successor's [s+0x18] if
     [s+0x20]!=0 (@0x14052b32b/334), sized_delete_thunk
     0x14095c65c(elem,0x148) (@0x14052b348), ptr_ring_shift_erase_at
     0x1408ba040 (@0x14052b352; D/F name). E8 x17 incl 779630 x4,
     85f6a0 @0x1408673e3 (F's r14 case 0xbb: rdx=r14 arg4 push --
     same shape). 779630 contract: rcx=lea[[rbx]+0x62c0],
     rdx=[rbp+0x90], r8=lea[[rbx]+0x64d0], r9=[r13+0x4098] holder.

  4. **526ea0 TRY-PLACE (main attached-voxel gate).** 787B region
     (38B head stub + main 0x140526ec6..0x1405271b3, dump
     e54_526ea0.txt): early-outs r8==0/rbx==0/r8==rbx ->
     return 0 (@0x140526ed9-ee); ring scan double-orientation
     match ([e+0xe8/+0x120] vs rsi/rbx, voxel12s both ways
     @0x140526f5f-fa7); if found-at--1 or exhausted -> gate
     0x1405271c0 (r9=rbx, r8=rsi, edx=[rbp+0x4f]) @0x14052700e;
     float reach: 0x1404c6420 transforms @0x140527065/b2, delta-
     squared, sqrt (sqrtpd / 0x1409db318 fallback @0x14052712a),
     threshold = stack float [rbp+0x77] else 40.0f @0x140bb4bb4
     (@0x1405270de/133); dist>thresh -> *out_byte([rbp+0x7f])=1,
     return 0 (@0x140527140-44); else if gate && kinds>0 &&
     52b060(ring=[rbp+0x47], body=rbx, temp)==-1 (sete @
     0x140527195-9d) -> return gate. 779630 site @0x140779a4d:
     rcx=rbx, edx=r12d, r8=[rbp-0x48], r9=&[rsp+0x70],
     [rsp+0x20]=rdi, [rsp+0x28]=&[rbp-0x40], [rsp+0x30]=xmm6,
     [rsp+0x38]=&[rbp+0x80]; je->0x14077a3fe = blocked.

  5. **527360 TRY-PLACE VARIANT.** 548B region (dump
     e54_527360.txt): kind gate k=[[[r9+0x58]]+0xe74]: allow iff
     k==edx || k==3 || (k==5 && edx!=0 && edx==k) || (k==8 &&
     edx==1) || (k==9 && edx==2) (@0x140527388-d0); 4c6420 world
     transform @0x14052742c; matrix on holder [r14+0x478] 0x18..
     0x88 @0x140527440-c5; reach dist vs stack float else 40.0f
     (@0x1405274d1/517); >thresh -> *out_stack38=1 return 0;
     else if bl && kind>0 && 52b060(ring=rbp, body=rdi,
     temp=&[rsp+0x30])==-1 -> return bl (@0x14052755d-65).
     779630 @0x140779cb6: rcx=rdi, edx=r12d, r8=r13, r9=rdi,
     temp=&[rsp+0x70], float=xmm6, pos=&[rbp+0x88]; je->ret =
     blocked. Twin of 526ea0 (same 40.0f default, same -1 test).

  6. **523330 PLACE SINGLE VOXEL (1611B, dump e54_523330.txt).**
     Gates r9/rdi/r15 @0x140523373-96; 4c6420 @0x1405233ea (bl);
     matrix on [r15+0x478] -> world pt; reach dist vs float
     [rbp+0xe0] else 40.0f @0x140bb4bb4 (@0x14052349d-b8);
     >thresh||!bl -> 0; alloc 0x148 @0x140523520 + zero 9a0e90 +
     init 534700 @0x140523540; ring-push ([r12], grow 8e2260
     @0x14052356a); fills [rsi+0xd0..0xf0] (temp12 + kind 0x147c
     @0x1405235b3 + id 0x178 @0x1405235c3 unpcklpd-packed),
     flags @+0x7c..0x80 from kind==5/8/9 sete (@0x14052361a-4a),
     float @+0x88=@0x140523650, [rdi+0x1288]=0; if kind==5||
     kind-8<=1 (@0x14052367b-86): 3b67d0 @0x1405236a4 -> 2e5010
     @0x1405236b1 -> 7B "Rope 2" compare vs 0x140b909c8
     (@0x1405236d2-e6) -> bl; link tail detaches prev via subobj
     vcalls +0x48 x4 (offsets +0x3b0/+0x620/+0x8b8/+0x2d8
     @0x140523745-6c et seq) + master +0x4a8/+0x4a0, writes
     [rdi+0x9d8]/[0x9a0]=[rsi+0x88]; [r15+0x4098]=rsi
     @0x1405238d9; finalize 51c790+51cb00; return rsi/0.
     779630 @0x14077a103: [rax+0x7c]=1 after second site.
     E8 x2, both 779630.

  7. **523e60 PLACE PAIRED VOXELS (2860B, dump e54_523e60.txt).**
     Twin with TWO bodies: resolves BOTH grids via 3b67d0
     (@0x140523ef7/fcf) with inline int3-transform fallback
     overwriting temps (@0x140523f2b-fa7 / @0x140524007-07f);
     paired-flag temp+0xe8 @0x14052411f; reach vs float arg11
     [rbp+0xe0] else 40.0f (@0x140524139); >thresh||!bl||!al ->
     0; alloc 0x148; branch byte arg12 [rbp+0xf0]==0 selects
     ring-A @+0x08 vs ring-B @+0x20 push (@0x1405241c9-28c);
     fills blockA +0xd0/+0xe0 (r13/rsi) and blockB +0x108/+0x118
     (r12/rdi) @0x1405242d9-35b; kind flags 3/5/8/9 for BOTH ->
     +0x7d..0x80 @0x140524374-3f9; +0x88=max(float,dist)
     @0x1405243ff-409; zero both [+0x1288]; "Rope 2" link tail
     (@0x14052445a-96) with detach vcalls +0x48 x4 / +0x4a8 /
     +0x4a0, cross-links [rsi+0xaa0]=rdi / [rdi+0xaa0]=rsi
     (@0x14052459b / @0x1405248e6), [rsi+0x9d8]/[rdi+0x9a0]=
     [rbx+0x88]; conditional finalize iff byte!=0
     (@0x140524902-956); return rbx/0. 779630 @0x140779b0f:
     [rax+0x8c]=[rcx+0x254]. E8 x3 (779630, 520190, 738700).

  8. **53c8d0 APPLY ITEM-KIND EFFECT (682B, dump e54_53c8d0.txt).**
     Gate [holder+8]==1 && edx<0xb @0x14053c8d5-e7; copies 28B
     record ([r8+0..0x18]) -> holder slot (28B stride:
     (edx+0x15)*0x1c @0x14053c8fb), zeroes
     [holder+0x380+edx*4] @0x14053c916; if edx==0xa: id=[r8]
     signed; gate dword [0x140cf5fe0+id*0xc8+3]==3 @0x14053c937
     (pass iff ==3 or id==0, else ret); id<=0x95 unsigned
     (@0x14053c94b ja -> [holder+0x3ed]=edx word @0x14053ca87);
     byte-table [0x14053cae4+id] -> jump table
     [0x14053caa4+slot*4]+0x140000000 (@0x14053c958-6c, jmp rcx).
     Tables are DATA after ret @0x14053ca9e (16 x i32 offsets;
     0x96 bytes values 0..15, 15=default->0x14053ca87). Handlers
     compute edx from [holder+0x140] flag (cmpb/cmovne pairs:
     3/6, 1/4, 2/5; neg/sbb/add: 8, 0xa, 0xc, 0x12, 0x10, 0xe,
     0x14 via setne, 0x18, 0x1a, 0x1c) -> [holder+0x1a4]=edx
     @0x14053ca8f, byte [holder+0x1a8]=1 @0x14053ca96. Mapped
     ids (byte-table non-15): 1,2,3,4,5,29,74,75,76,77,78,79,80,
     149. Non-0xa kinds only copy record + zero slot timer.
     E8 x14 incl 779630 x4 @0x140779b48/dc9/@0x14077a167/2bb
     (rcx=rsi, edx=r10d/r12d, r8=&[rsp+0x70]).

  9. **PRODUCER SHAPES (no E rename; B/G lane bodies).**
     54e930 (23,788B, sole caller 54bb20 @0x14054c72f = G's
     tick_all_vehicle_components): wire-48 site @0x14054fad9
     alloc 0x30 wire 0x30 vt 0x140b6eaf8; fields +0x10=
     [bodyB+0x178] (ebx @0x14054faf5), vec12 xmm6 movsd ->
     +0x14 (@0x14054fafa), +0x1c=esi [r15+0x20] (@0x14054fb01),
     +0x20=[bodyA+0x178] (edi @0x14054fb06), vec12 xmm7 ->
     +0x24 (@0x14054fb0b), +0x2c=r14d (@0x14054fb12); ring-push
     ([rbx] peer queue, grow @0x14054fb39). x7 sites s53; this
     session verified site 1 shape only.
     760950 (4,966B, callers 75fc60 @0x140760907/92c):
     wire-51 sites @0x140761392/1795/1c25 alloc 0x30 wire 0x33
     vt 0x140bafc28 (@0x14076138c-96 etc); site1: +0x10=
     ebx=[phys+0x250->+0x178] (@0x14076136d), +0x14=
     edi=[phys+0x268] (@0x140761360), +0x18..0x2f = 6x movss
     xmm9/7/6/14/11/10 (@0x1407613af-cb); ring [r14+0x18] push
     (@0x1407613f1). Sites 2/3 same skeleton with rotated xmm
     order (@0x1407617b1-ce / @0x140761c41-5d), same +0x178/+0x268
     sources. Head: [r9+0x28]->[+0x718] float load, 0.5f const
     0x140bb413c @0x1407609f1, count ebx=[+0x140] gate >=4
     -- force-ish sampling loop; B owns semantics.

- Proposed fixes: none applied (read-only; no patch proposed).
  Perf/bug notes for a human (no change without counts):
  (a) 3b68e0/3b67d0 full-grid linear scans (2 vcalls/voxel) are
      called from placement paths (523330/523e60 twice each,
      779630 x5, 751d70) -- if placement is per-tick on large
      grids this is O(n) per interact; spatial-hash indexing
      would help but counts unverified here.
  (b) 53c8d0's id gate reads dword+3 of a 0xc8-stride global
      table at 0x140cf5fe0 with only an unsigned <=0x95 check
      BEFORE the table read -- id is signed-movslq'd, so negative
      ids pass the ja (unsigned high) only if... actually
      movslq negative -> huge unsigned -> ja taken -> word store
      path, safe. Noted as checked-safe, not a bug.
  Standing proposals unchanged (s13 sea-floor copy, s17-20 dims
  clamp, s24/s25 list0 alloc count 4), all pending human review.

- Exact next steps for the following session:
  1. PARKED (do not re-census, needs Ghidra/dynamic worker):
     host+0x12200 drain, body+0x238 consumer, entry+0x178
     reader. hf+0xc8 CLOSED (s37/s38). body+0x510/+0x528
     lifecycle CLOSED (s40). Cell install path CLOSED (s41).
     Tile scatter/create chain CLOSED (s42). Overlap scan
     8e2570 CLOSED (s43+s44). Tile-grid wrappers + payload
     CLOSED (s45). Payload owner + codec tail CLOSED (s46).
     852eb0 remainder + factory table + getter census
     CLOSED (s47). Delegate helpers (66) + builders
     22cf40/22f470 CLOSED (s48). Ctor 21f920 + queue helpers +
     E-band slot0s CLOSED (s49). 852eb0-sender codec set + 22d250 +
     handler 783450 CLOSED (s50). Neighbouring slot0s 221250/2212d0
     + inventory makers 22fe80/22ff70/225020 + handler 783690
     CLOSED (s51). Slot0 221470 + wire5/8/11 factory-inline
     census + handler 779630 (+783690 rdx resolved) CLOSED (s52).
     Neighbouring slot0 run 221560/2217b0/221950/221b20/221cc0 +
     shared 221c20 corroboration + sync_item_slot 233940 +
     makers 22e7d0/22e8b0/237540 + editor dims trace (s20 step 1,
     s19 wording corrected) CLOSED (s53). 779630 callees
     526ea0/523e60/527360/52b060/52b230/523330/53c8d0/3b67d0/3b68e0
     + wire48/51 producer shapes CLOSED (s54). Do not re-open
     without new evidence.
  2. G/A/B/F handoffs outstanding (s30/s33/s34/s39/s41) unchanged --
     await responses. New s54 notes: 779630's full callee set now
     named (F/J own receive semantics; placement helpers 523330/
     523e60/526ea0/527360 + grids 3b67d0/3b68e0 + rings 52b060/
     52b230 + item-effect 53c8d0 are E-recorded shapes); wire48
     producer body 54e930 is under G's 54bb20 (no E rename -- G/B
     if they want the tick-body walk); wire51 body 760950 is
     B-lane force sampling (E records x3 site shapes only);
     sibling 52b130 paired-find recorded unclaimed in TYPES-E
     (F/B to name with caller census). Coordinate sea-floor fix
     (s13) with G unchanged.
  3. Still open: 49bb80 containers beyond decoded reset/clear
     fragments (B lane); definition+0x58 (B); dims clamp (s17-20)
     and list0 alloc (s24/25) pending human review; editor flag
     byte [[editor+0xe38]] writers (B lane, s32). Optional small
     E-lane follow-ups if wanted: census + name 52b130 paired-find
     (2-line raw E8 census over .text, dump tail in e54_52b060.txt);
     decode 751d70 (the other 526ea0/527360/52b060/3b67d0/3b68e0
     caller cluster) if F/B want the twin handler; trace
     editor+0x1588 ctx writers (needs Ghidra field-xref -- B lane
     better placed, s53 parked). Restore PROGRESS-E sessions 1-12
     if transcripts surface; keep appending (do not overwrite).

## 2026-12-09 16:38 UTC (session 55)

- What I looked at this session: FOCUS.md, ../GOAL.md, PROGRESS-E sessions
  47-54 (live file /root/stormworks-re/PROGRESS-E.md; in-dir
  worker-E/PROGRESS-E.md still absent, sessions 1-12 still missing),
  SYMBOLS-E (634 lines pre-session) / TYPES-E tails, REJECTED.txt
  (unchanged: B x2, E:383 stale s27 line long-fixed s29, K x1),
  CONFLICTS.md (no rows for 52b130/751d70; grep verified).
  Cross-checked SYMBOLS-A..K: no worker claims 0x14052b130 or
  0x140751d70 as entries (B names only the caller 0x14074f260
  outgoing_state_serializer_mode_pass; F mentions 52b230 only).
  Took both session-54 next-step-3 follow-ups: (a) census + name
  52b130 paired-find; (b) decode 751d70 (the other
  526ea0/527360/52b060/3b67d0/3b68e0 caller cluster). Editor+0x1588
  ctx writers NOT taken (needs Ghidra field-xref, B better placed --
  s53 park stands). No Ghidra/REA per FOCUS; objdump + python/pefile
  (PhysicsWorks/scripts/progress.py parse_pe, full-.text raw rel32
  E8/E9 census, qword scan, .pdata containing check, JT parse
  @0x1408682bc) only. Binary SHA-256 re-verified
  d854d69835917fc538e1a47216679729d26550ac96f94fead69109d8480c86e0.
  New scratch in /root/stormworks-re/worker-E/: e55_scan.py,
  e55_52b130.txt (full 241B body), e55_52b060.txt (sibling head),
  e55_85f6a0_pairedctx.txt (both call sites + tails),
  e55_751d70_head.txt, e55_751d70_526sites.txt,
  e55_751d70_mid.txt, e55_751d70_tail520.txt.
  SYMBOLS-E/TYPES-E session-55 blocks appended (2 new SYMBOLS
  lines -> 637 total; every address containing()==self verified).

- Concrete findings:

  1. **52b130 PAIRED-FIND DECODED + NAMED (241B, CLOSES s54 sibling).**
     `voxel_ring_find_index_by_voxel12_pair_ids 0x14052b130`:
     ring {buf@+8, cap@+0x10, head@+0x14, count@+0x18}; count==0 ->
     -1 @0x14052b158/1fc; loop i<count with idx=(head+i)%cap
     (div @0x14052b185), elem=buf[idx] (ptr ring, mov (%r12,%rdx,8)
     @0x14052b188). STRICT match requires ALL of: [elem+0xd0]==edx
     @0x14052b18c, [elem+0x108]==r8d @0x14052b195, [elem+0xd4]==r9d
     @0x14052b19d, [elem+0x10c]==stack-arg @0x14052b1a6,
     [elem+0xd8/dc/e0]==voxel12-A (ptr arg [rsp+0x48] @0x14052b15e)
     @0x14052b1ae-cc, [elem+0x110/114/118]==voxel12-B (ptr arg
     [rsp+0x50] @0x14052b163) @0x14052b1ce-eb; hit -> return index
     r10d @0x14052b21c, else -1 @0x14052b1fc. Contrast 52b060 (s54):
     body-PTR + ONE voxel12, either orientation (A or B); 52b130 is
     four ID dwords + BOTH voxel12s, no orientation choice, and never
     reads the body-ptr fields +0xe8/+0x120 -- the network-apply twin
     (wire carries ids, not local pointers). Full-.text raw census
     (e55_scan.py): exactly 2 E8 callers, 0 E9, 0 qword refs -- both
     inside dispatcher 0x14085f6a0: tag 186 case @0x14086723c
     (JT idx185 -> @0x14086723c verified s55) call @0x1408672b2 with
     rcx=[[r13+0xce190]+0x38]+0x62c0 ring, edx=[r12+0x10],
     r8d=[r12+0x24], r9d=[r12+0x14], stack20=[r12+0x28],
     stack28=&[rbp+0x260] (voxel from [r12+0x2c]+[r12+0x34]),
     stack30=&[rbp+0x270] (voxel from [r12+0x18]+[r12+0x20]);
     miss -> je-drop @0x14085f978; hit -> 0x1408bac00 ring-b lookup
     @0x1408672d4, then float gate comiss [r12+0x38]-[rax+0x88]
     via 0x140173fd0 @0x1408672f4/2fc (jbe drop), store + queue
     @0x140867309/31b. Tag 187 case @0x140867325 (idx186) call
     @0x14086739b with identical args (frame locals @0x140867337);
     hit -> byte [r12+0x38]!=0 ? erase via 52b230 @0x1408673e3
     (rcx=ring+0x62c0, rdx=r14, r8=&game+0x18590, r9=[rbx]+0xe8)
     : assign [rax+0xe8]=rdi @0x140867406 + [rax+0x120]=rdi
     @0x140867426 + 51ce20 re-link @0x140867453. F owns 186/187
     receive semantics; E claims the find entry only.

  2. **751d70 IDENTITY: 34,592B twin of 779630's placement cluster,
     but a PICK/TRy/format path -- it never attaches.** Full census
     this session (parse_pe + raw E8 over its span): 146 unique
     callees, 1575 E8 sites. E-anchor cluster (verified per-site):
     3b68e0 nearest x3 (@0x14075533b/@0x140755515/@0x140755a4b --
     the third followed by [rax+0x18]+0x20 transform chain @
     0x140755a50-76), 52b060 x2 (@0x14075539f + @0x140755aa2:
     rcx=[[r15]+0x62c0] ring @0x140755a7e, js -> 0x140755db9 skip,
     then byte [rax+0x5c] gate @0x140755ab6 + crosslink compare
     [elem+0xe8]/[elem+0x120] vs rsi @0x140755ad2-ee), 3b67d0 x1
     (@0x140755592), 526ea0 x1 (@0x14075566f: test al jne
     0x1407557ff place-ok, else byte [rbp-0x80] gate @0x14075567c
     -> format block), 527360 x1 (@0x1407557f2: test al je
     0x14075567c retry-526ea0-out, [rax+0x5c] byte gate
     @0x140755806). ZERO calls inside to 52b130/523330/523e60/
     53c8d0/52b230 (census 0) -- unlike 779630 (which attaches via
     523330/523e60 and syncs via 237540), 751d70 only PICKs
     (3b67d0/3b68e0), CHECKs presence (52b060), and TRYs the two
     gates (526ea0/527360) on their boolean results, then formats
     outcomes. Head (dump e55_751d70_head.txt): ~0x2cc8 frame
     (alloc-check call 0x1409d6c10 @0x140751d8a, cookie @0x140751da4),
     then a repeated string-format block family: 17b4a0/17b9a0
     copy/append pairs with literals "[" (0x140b8e320), "]"
     (0x140b8dd8c), " " (0x140b87cec), frees via 0x1409b6ac0, and
     allocs via 0x14020e550 with edx immediates 0x953/0x70e/
     0x954/0x70f (line-number-shaped) -- a debug/log formatter over
     string locals, consistent with a "why can't I place here"
     diagnostic print. Callers (2 E8, 0 E9/qword):
     @0x140751b8d inside outgoing_state_serializer_mode_pass
     0x14074f260 (B name; result rax -> [rsi]+0xc dword read +
     17ca10 string-reserve -- caller consumes a string RESULT,
     consistent with format-to-string), and @0x14077dbc6 inside
     0x14077d860 (rax -> [rsp+0x60], then alloc 0x18 with vt
     0x140b13308 holder -- caller wraps the result). Name
     `apply_player_interaction_voxel_attach` is a STRUCTURE name
     only (entry + anchor cluster); the 34.5KB middle (146 callees,
     mostly 17b* string helpers x510/x257/x179/x111) is NOT decoded
     -- F/B to name semantics. Perf note (no counts): the format
     blocks run per try-failure with multiple 17b9a0 copies +
     17b520 frees; if this is a per-frame hover diagnostic on large
     vehicles it is allocation-heavy -- flagged for profiling, no
     change proposed.

  3. **Negative / housekeeping.** Zero qword refs to 52b130/751d70
     (direct-call only). CONFLICTS.md / REJECTED.txt have no rows for
     either address (grep verified). 852eb0/85f6a0 rows left as-is
     (no re-verification claimed). The s54 "sibling 52b130 not
     claimed" TYPES-E note is superseded by the s55 block (last
     line wins in SYMBOLS-E; TYPES blocks append-only).

- Proposed fixes: none applied (read-only; no patch proposed).
  Perf/bug notes for a human (no change without counts):
  (a) 52b130 does a full linear ring scan with div per elem
      (@0x14052b185) on every tag-186/187 receive -- same O(n) shape
      as 52b060 (s54); negligible per-event, flagged only if burst
      traffic profiles hot. (b) 751d70's try-fail format path
      allocates/frees many string buffers per failure (17b* x~1000
      sites); if reachable per-frame, caching the message would
      help -- counts unververified, no change proposed.
  Standing proposals unchanged (s13 sea-floor copy, s17-20 dims
  clamp, s24/s25 list0 alloc count 4), all pending human review.

- Exact next steps for the following session:
  1. PARKED (do not re-census, needs Ghidra/dynamic worker):
     host+0x12200 drain, body+0x238 consumer, entry+0x178
     reader. hf+0xc8 CLOSED (s37/s38). body+0x510/+0x528
     lifecycle CLOSED (s40). Cell install path CLOSED (s41).
     Tile scatter/create chain CLOSED (s42). Overlap scan
     8e2570 CLOSED (s43+s44). Tile-grid wrappers + payload
     CLOSED (s45). Payload owner + codec tail CLOSED (s46).
     852eb0 remainder + factory table + getter census
     CLOSED (s47). Delegate helpers (66) + builders
     22cf40/22f470 CLOSED (s48). Ctor 21f920 + queue helpers +
     E-band slot0s CLOSED (s49). 852eb0-sender codec set + 22d250 +
     handler 783450 CLOSED (s50). Neighbouring slot0s 221250/2212d0
     + inventory makers 22fe80/22ff70/225020 + handler 783690
     CLOSED (s51). Slot0 221470 + wire5/8/11 factory-inline
     census + handler 779630 (+783690 rdx resolved) CLOSED (s52).
     Neighbouring slot0 run 221560/2217b0/221950/221b20/221cc0 +
     shared 221c20 corroboration + sync_item_slot 233940 +
     makers 22e7d0/22e8b0/237540 + editor dims trace CLOSED (s53).
     779630 callees 526ea0/523e60/527360/52b060/52b230/523330/
     53c8d0/3b67d0/3b68e0 + wire48/51 producer shapes CLOSED (s54).
     Paired-find 52b130 (tags 186/187) + twin handler 751d70
     structure (pick/check/try, never attaches) CLOSED (s55).
     Do not re-open without new evidence.
  2. G/A/B/F handoffs outstanding (s30/s33/s34/s39/s41) unchanged --
     await responses. New s55 notes: 52b130 strict paired-find
     decoded for F (tags 186/187 receive shapes recorded, semantics
     F's); 751d70 named structurally only -- F/B to decode its
     34.5KB middle / caller 77d860 if wanted (B owns 74f260 caller).
     Coordinate sea-floor fix (s13) with G unchanged.
  3. Still open: 49bb80 containers beyond decoded reset/clear
     fragments (B lane); definition+0x58 (B); dims clamp (s17-20)
     and list0 alloc (s24/25) pending human review; editor flag
     byte [[editor+0xe38]] writers (B lane, s32). Optional small
     E-lane follow-ups if wanted: decode 751d70's middle format
     blocks (literals @0x140b8e320 family, alloc edx 0x953/0x70e/
     0x954/0x70f) to name the diagnostic path; census caller
     0x14077d860 (1046B) if F wants it; trace editor+0x1588 ctx
     writers (needs Ghidra field-xref -- B lane better placed,
     s53 parked). Restore PROGRESS-E sessions 1-12 if transcripts
     surface; keep appending (do not overwrite).

## 2026-12-09 16:41 UTC (session 56)

- What I looked at this session: FOCUS.md, ../GOAL.md, PROGRESS-E sessions
  47-55 (live file /root/stormworks-re/PROGRESS-E.md; in-dir
  worker-E/PROGRESS-E.md still absent, sessions 1-12 still missing),
  SYMBOLS-E (637 lines pre-session) / TYPES-E tails, CONFLICTS.md (no rows
  for any s56 address; grep verified), REJECTED.txt (unchanged),
  PROGRESS-F line 301 (seg0 type-13 note, corroborated below),
  SYMBOLS-D/PROGRESS-D (0x14075a490 neighbour noted, not this lane).
  Took both session-55 next-step-3 follow-ups: (a) decode 751d70's middle
  format blocks (literals + alloc edx ids) to name the diagnostic path;
  (b) census caller 0x14077d860 (1046B). Editor+0x1588 ctx writers NOT
  taken (needs Ghidra field-xref, B better placed -- s53 park stands).
  No Ghidra/REA per FOCUS; objdump + python/pefile
  (PhysicsWorks/scripts/progress.py parse_pe, full-.text raw rel32
  E8/E9 census, JT parse @0x1408682bc idx12, MSVC RTTI COL/TD parse) only.
  Binary SHA-256 re-verified
  d854d69835917fc538e1a47216679729d26550ac96f94fead69109d8480c86e0.
  New scratch in /root/stormworks-re/worker-E/: e56_scan.py/_out.txt
  (census + literals + COL), e56_scan2.py/_out.txt (751d70 interval
  true-E8 census + helper censuses + JT), e56_77d860_full.txt,
  e56_860ed7_ctx.txt, e56_694200.txt, e56_751d70_full.txt (7861 lines),
  e56_751cf0.txt, e56_75a490.txt, e56_751b8d_ctx.txt.
  SYMBOLS-E/TYPES-E session-56 blocks appended (3 new lines -> 641;
  every address containing()==self verified; 751d70 name CORRECTED --
  see finding 1).

- Concrete findings:

  1. **751d70 IDENTITY CORRECTED: it is a text formatter via
     `build_interaction_result_text`, NOT an attach fn (s55 name
     superseded).** 34,592B .pdata 0x140751d70..0x14075a490, containing()==self.
     Result ABI: rcx = result str16 {buf@+0, len@+8, cap@+0xc} (r12=rcx
     @0x140751dae, ret rax=r12 @0x14075a461). Arg5 = byte* status flag:
     [rbp+0x2c38] -> [-0x28] @0x140751dbc-c3, set 1 on picked-success paths
     (@0x14075a2ad-b1). Accumulators [-0x68] / [rsp+0x48]: concats via
     0x14017b9a0, commits via 0x14017b870 (x49) / 0x14017ba30 (x111),
     final copy 0x14017b450(dst,src) @0x14075a415. Head (x5, @0x140751e09/
     0x140751ed2/0x140751f9b/0x140752063/0x14075212b): keybind singleton
     0x14021abb0 (C/K get_keybind_table_singleton, table 0x140d07a80) +
     entry+0x688/+0x6e0/+0x8f0/+0x948/+0x738 -> format_effective_key_binding_name
     0x140213c70 (C name) -> "[key] binding" bracket blocks: assign "["
     (@0x140b8e320) via pw_str_assign_cstr 0x14017b4a0 (J/B), append
     binding name, append "]" (@0x140b8dd8c), preceded by " " (@0x140b87cec)
     + localized_string_by_id 0x14020e550 (F/H) names (head ids
     0x186/@0x14075266c, 0x185 x2, 0x885, 0x187, 0x62b -- the s55 "alloc edx"
     family is STRING IDS, not line numbers: id*24 table lookup, F:156/H:292).
     Middle gates: interaction byte [rbp+0x2c48]+0x5c (cmpb sites throughout)
     and mode dword [r14] (0x16 float-table via sole-outside-751d70
     0x14021d370 float_of_mode @0x1407555a5/77a; 0x1c cmp @0x140754e93/0x1407550b8;
     float 1.0f-via-table in 779630-twin branch @0x14075559b-5b3). The E-anchor
     pick/check/try cluster (@0x14075530e-db9, s55) is UNCHANGED but feeds
     TEXT: 526ea0 success @0x14075566f jne 0x1407557ff -> " " + localized 0x70e
     (@0x14075583a) + name via copy fns 0x14021d5d0/0x14026b8c0 (@0x1407558b2/c2)
     -> 0x14017b870 commit @0x1407558d3; fail byte [-0x80] @0x14075567c ->
     0x953 @0x1407556f8 (+21d5d0 name @0x1407556c7) then jmp tail
     0x140755e97; no-holder ([r13+0x4098]==0 @0x140755691/[r14+0xc]==0
     @0x140755686) -> 0x954 @0x140755945 (+ name @0x1407559aa). 527360
     @0x1407557f2 je 0x14075567c (shared fail); tail @0x140755a16:
     [rsp+0x40] byte / sil gates -> 3b68e0 @0x140755a4b -> 52b060
     @0x140755aa2 (js->0x140755db9, [rax+0x5c] @0x140755ab6) -> crosslink
     fmt 0x70f @0x140755b39/0x140755c9a -> 0x14017b870 @0x140755bd9, then
     destroys. Vehicle tail @0x14075a2b9: [r15+0x54c]==-1 skip, else
     0x140590370 lookup @0x14075a2d3 -> 0x62b text @0x14075a365 + type-name
     via table 0x140cefea0 stride 0x100 idx=[rdi] @0x14075a3a7-b5 ->
     [[-0x28]]=1 @0x14075a2ad-b1. True-E8 census (s56 scan2, operand-byte
     garbage targets excluded): 1575 sites = 17b* ~1208 (17b520 x510,
     17b9a0 x257, 17b4a0 x179, 17ba30 x111, 17b870 x49, 17b450 x24,
     +fragments) + 20e550 x94 + free 9b6ac0 x79 + light/physics helpers
     (17aad0/17a790/4c6420-family 588fd0/5493d0/54c8a0); ZERO attach calls
     (52b130/523330/523e60/53c8d0/52b230 = 0, re-verified). Both callers
     consume a string16 RESULT and enqueue it: 74f260 @0x140751b8d
     rax->rsi, copy {len@[rsi+8] inc, buf@[rsi], [rsi+0xc] cap->rcx} then
     logic_event_queue_push 0x140236ed0 @0x140751be0 (dump e56_751b8d_ctx);
     77d860 @0x14077dbc6 (finding 2). The s55 "try-fail diagnostic twin"
     reading was half-right: this is the TEXT twin of 779630 -- 779630
     ATTACHES (523330/523e60) and syncs; 751d70 describes the SAME
     pick/try outcomes as localized text for the logic queue.

  2. **HANDLER 0x14077d860 DECODED: `apply_link_vehicles_interaction_request`
     (1046B, wire 13) -- SOLE caller is dispatcher 0x14085f6a0 JT idx12.**
     Verified s56: JT @0x1408682bc idx12 -> 0x140860e8e (IB-relative parse).
     Caller setup @0x140860e99-0x140860ed7 (dump e56_860ed7_ctx): rcx =
     [game+0xce190]+0x38, edx = u16[r12+0x10], r8d = [r12+0x14], r9d =
     [r12+0x18], stack20-mode = ([game+0xce190+0x1afb]==0 ? [rsi+0x58] : 3)
     @0x140860e99-a7, [rsp+0x20]=game+0xce600, [rsp+0x28]=rsi,
     [rsp+0x30]=r15, [rsp+0x38]=mode. This CORROBORATES F's PROGRESS-F
     seg0 note ("type 13 case forwards u16 +0x10/+0x14/+0x18 into sim
     subobject via 0x14077d860, mode from byte[sim+0x1afb]") with a full
     own-body decode (dump e56_77d860_full.txt). Body: r8d==r9d -> early
     ret @0x14077d860-63; r15=rcx holder, core=[rcx]; both ids resolved
     via F's game_object_lookup_by_id98_linear_scan 0x140546e20 on
     core+0x6378 ring (@0x14077d89b/af; null -> jmp tail @0x14077dc5b --
     formatter STILL runs); slot+0xf0 vcall on each (@0x14077d8cf/8e4,
     null -> tail); two binary searches of core+0x6380 ring by
     [elem+0x98]==r8d/r9d (div cap @0x14077d957/9c7; hits jmp
     0x14077da47/4f clearing r12d) -> rbp/rdi (0 if miss); slot+0xf0
     results rsi/rbx @0x14077d9fe/0d. Branch on [rbx+0x28c]:
     ==5 (already linked) -> 0x140544700([core+0x64d0], rbx) @0x14077da3d
     once then tail; ==0 -> set [rbx+0x28c]=5 @0x14077da5c + attach writes
     ([rbx+0x7e0]=r12d, [rbx+0x728]=rbp, [rbx+0x730/740] cross-links copied
     from [rsi+0x730/740] @0x14077dac8-e2, free [rbx+0x748] if
     [rbx+0x750]!=0 @0x14077da92-99 + zero, [rbx+0x795]=1 @0x14077db1f,
     [rdi+0x3ac]=1 @0x14077da15 when rdi!=0) + if [rbx+0x2168]!=0 call
     0x1407690f0(r15, rbx, &zero16) @0x14077db5a; other values -> tail.
     TAIL IS UNCONDITIONAL (every abort lands @0x14077db5f): stack locals
     built (@0x14077db5f-bb: flag bytes d0=1/c8=0, [rsp+0x40]=&[rsp+0xf8],
     [rsp+0x38]=[rsp+0xe8], [rsp+0x30]=&[rsp+0xc8], [rsp+0x28]=&[rsp+0xd0],
     [rsp+0x20]=[rsp+0xf0]; r9=rsi, r8=rbp=[rsp+0xe0], rdx=&[rsp+0x50],
     rcx=r15), call 751d70 @0x14077dbc6; rax->rbx; alloc 0x18 via
     0x14095ca68 @0x14077dbd8, vt store 0x140b13308 @0x14077dbe5 then
     OVERWRITE 0x140b7c070 @0x14077dbf6, [obj+8]=0, init str16 via
     0x14017b550 @0x14077dc09, copy result ({buf=[rbx], len=[rbx+8] inc,
     cap=[rbx+0xc]} reserve @0x14077dc16 + memcpy @0x14077dc2f),
     [obj+0x10]=len @0x14077dc37, enqueue logic_event_queue_push
     0x140236ed0(rbp, rsi) @0x14077dc40, free result buf @0x14077dc4e.
     Census: 1 E8, 0 E9/qword (s56 raw). F owns wire-13 semantics; E
     claims handler entry + formatter tail only. Helpers inside (typed
     in TYPES-E s56, NOT claimed): 0x1407690f0 (5 sites), 0x140544700
     (5 sites).

  3. **EVENT CLASS `c_event_logic_to_game` (base vt 0x140b13308) +
     derived overwrite.** COL* @vt-8 = 0x140bd96a8 sig=1/off=0/cd=0,
     TD 0x140ce2df8 ".?AUc_event_logic_to_game@@" (pefile-verified s56).
     Slot0 0x140694200 (42B: set vt, sized-delete 8B when dl&1 @0x140694218,
     ret); slot1 0x14008fcf0 return-null stub. Instance (77d860): alloc
     0x18, base store then OVERWRITE derived vt 0x140b7c070 (COL/TD NOT
     parsed s56 -- name left to F), payload {str16 @+0x08, len @+0x10}.
     Same base->derived shape as G's enqueue_logic_chat_message_event
     0x1406945b0 (base 0x140b13308 -> derived chat 0x140aeace0). The
     77d860 enqueue goes to rbp=[rsp+0xe0] (caller arg2 r15 = game/ctx)
     via G's logic_event_queue_push 0x140236ed0 -- the game->logic queue,
     NOT a network peer queue. So the wire-13 path is: network request ->
     local link-state write (gated) -> interaction-text build (always) ->
     logic-queue event carrying the text. Recorded so nobody treats the
     formatter tail as dead-on-abort.

  4. **Neighbouring chunks (NOT claimed).** 0x140751cf0 (119B, dump
     e56_751cf0.txt) immediately precedes 751d70: inits a result-shaped
     object {word0=0, qwords +8/+0x10=0, reserve+memcpy NUL @0x140ae18ee,
     dword+0x18=1, word+0x1c=0, byte+0x1e=0, dword+0x20=0,
     qword+0x24=0x42c80000 (100.0)} -- a constructor for the SAME holder
     family 751d70 reads (D already cites 751cf0 as a sim-ctor callee head,
     PROGRESS-D:344; E makes no name claim). 0x14075a490 (302B, dump
     e56_75a490.txt) follows 751d70: listener spatial-grid env check (D
     name context: reached by jmp from 0x14075a490 @0x14075a97c to
     underwater-EQ preset 0x14028ab50 per SYMBOLS-D:25) -- audio lane,
     not claimed here.

- Proposed fixes: none applied (read-only; no patch proposed).
  Perf/bug notes for a human (no change without counts):
  (a) Cost shape: 751d70 does ~1200 string-helper calls + 94 localized
      lookups + 79 temp frees per invocation, EVEN on the 77d860 abort
      paths (null vehicle / null slot+0xf0 / self-link-adjacent misses
      still run the full formatter then enqueue). If wire-13 traffic is
      per-interact (proximity), this is allocation-heavy per event;
      counts unverified (no dynamic data) -- flagged for profiling only.
  (b) The unconditional tail (finding 2) means a failed link still emits
      a logic-queue text event. That may be intended (feedback text);
      recorded so a human does not "fix" it as dead code.
  Standing proposals unchanged (s13 sea-floor copy, s17-20 dims clamp,
  s24/s25 list0 alloc count 4), all pending human review.

- Exact next steps for the following session:
  1. PARKED (do not re-census, needs Ghidra/dynamic worker):
     host+0x12200 drain, body+0x238 consumer, entry+0x178 reader.
     hf+0xc8 CLOSED (s37/s38). body+0x510/+0x528 lifecycle CLOSED (s40).
     Cell install path CLOSED (s41). Tile scatter/create chain CLOSED (s42).
     Overlap scan 8e2570 CLOSED (s43+s44). Tile-grid wrappers + payload
     CLOSED (s45). Payload owner + codec tail CLOSED (s46).
     852eb0 remainder + factory table + getter census CLOSED (s47).
     Delegate helpers (66) + builders 22cf40/22f470 CLOSED (s48). Ctor
     21f920 + queue helpers + E-band slot0s CLOSED (s49). 852eb0-sender
     codec set + 22d250 + handler 783450 CLOSED (s50). Neighbouring slot0s
     221250/2212d0 + inventory makers 22fe80/22ff70/225020 + handler
     783690 CLOSED (s51). Slot0 221470 + wire5/8/11 census + handler
     779630 CLOSED (s52). Slot0 run + sync_item_slot + makers +
     editor dims trace CLOSED (s53). 779630 callees + wire48/51 shapes
     CLOSED (s54). Paired-find 52b130 (tags 186/187) CLOSED (s55).
     Formatter 751d70 (CORRECTED name) + handler 77d860 (wire 13) +
     c_event_logic_to_game base vt CLOSED (s56). Do not re-open without
     new evidence.
  2. G/A/B/F handoffs outstanding (s30/s33/s34/s39/s41) unchanged --
     await responses. New s56 notes: 751d70 is build_interaction_result_text
     (text twin of 779630; F/B own interaction semantics); 77d860 is the
     wire-13 link-request handler (corroborates F PROGRESS-F:301 seg0
     type-13 note; derived vt 0x140b7c070 COL/TD unparsed -- F to name);
     helpers 0x1407690f0/0x140544700 typed-not-claimed in TYPES-E s56
     (F/B to name with caller census if wanted). Coordinate sea-floor
     fix (s13) with G unchanged.
  3. Still open: 49bb80 containers beyond decoded reset/clear fragments
     (B lane); definition+0x58 (B); dims clamp (s17-20) and list0 alloc
     (s24/25) pending human review; editor flag byte [[editor+0xe38]]
     writers (B lane, s32). Optional small E-lane follow-ups if wanted:
     parse derived vt 0x140b7c070 COL/TD (name the wire-13 text event
     class for F); census 0x1407690f0/0x140544700 callers if F/B want
     them named; decode 751cf0 ctor neighbours in the sim-ctor cluster
     (D lane overlap -- coordinate first). Restore PROGRESS-E sessions
     1-12 if transcripts surface; keep appending (do not overwrite).

## 2026-12-09 16:52 UTC (session 57)

- What I looked at this session: FOCUS.md, ../GOAL.md, PROGRESS-E sessions
  47-56 (live file /root/stormworks-re/PROGRESS-E.md; in-dir
  worker-E/PROGRESS-E.md still absent, sessions 1-12 still missing),
  SYMBOLS-E (641 lines pre-session) / TYPES-E tails, CONFLICTS.md /
  overrides.txt (no rows for any s57 address; grep verified),
  REJECTED.txt (unchanged: B x2, E stale s27 line, K x1).
  Took both session-56 leftover follow-ups: (a) parse derived vt
  0x140b7c070 COL/TD to name the wire-13 text event class for F;
  (b) census helpers 0x1407690f0 / 0x140544700. Editor+0x1588 ctx
  writers NOT taken (needs Ghidra field-xref, B better placed --
  s53 park stands). No Ghidra/REA per FOCUS; objdump + python/pefile
  (PhysicsWorks/scripts/progress.py parse_pe, MSVC RTTI COL/CHD/BCD
  parse, full-.text raw rel32 E8/E9 census, .pdata fragment walk,
  RIP-lea target scan) only. Binary SHA-256 re-verified
  d854d69835917fc538e1a47216679729d26550ac96f94fead69109d8480c86e0.
  New scratch in /root/stormworks-re/worker-E/: e57_scan.py/_out.txt
  (RTTI + census, fixed format bug), e57_scan2.py/_out.txt
  (fragments + true-E8 + chat-vt check), e57_7690f0.txt,
  e57_544700.txt (head only -- superseded), e57_544700_full.txt,
  e57_6957d0.txt, e57_3885c0.txt, e57_symbols.txt, e57_types.txt.
  SYMBOLS-E/TYPES-E session-57 blocks appended (5 new SYMBOLS
  lines -> 647; every address containing()==self verified except
  slot1 0x1403885c0 which has NO .pdata entry -- recorded as such).

- Concrete findings:

  1. **DERIVED VT 0x140b7c070 PARSED: `c_event_logic_to_game_set_interactable_label`.**
     COL* @[vt-8] = 0x140bf0848 (sig=1, pClassDescriptorOffset=0,
     cdOffset=0, pTD RVA 0xccd4f0 -> VA 0x140ccd4f0, pCHD RVA 0xbdfa78).
     TD @0x140ccd4f0 (.data): name@TD+16 =
     ".?AUc_event_logic_to_game_set_interactable_label@@" (pefile-verified
     s57; TD qwords [0x140a97e18, 0, name...]). CHD @0x140bdfa78:
     nBases=2, BCA RVA 0xbcd810. base[0] BCD 0x140bda920 -> self TD
     0x140ccd4f0, numContainedBases=1, PMD mdisp=1 (virtual base);
     base[1] BCD 0x140bddc58 -> base TD 0x140ce2df8
     ".?AUc_event_logic_to_game@@" (the s56 base). Exactly 2 slots:
     slot0 = 0x1406957d0 (.pdata 0x1406957d0..0x140695823, dump
     e57_6957d0.txt), slot1 = 0x1403885c0 (6B: mov eax,0x2f; ret --
     event-type-id 47; NO .pdata entry, prev chunk 0x1403880e0 ends
     0x1403885b9, next chunk 0x1403885d0, dump e57_3885c0.txt).
     Bytes after slot1 are ASCII "torque_gearbox_2" (verified s57 hex
     dump @ fileoff 0xb7a870) -- not slots. Slot0 body: free str16 buf
     [this+0x08] via 0x1409b6ac0 @0x1406957ed, zero [this+0x10]
     @0x1406957f4, restore BASE vt 0x140b13308 @0x1406957f8-ff, sized-
     delete 0x18 when flags&1 via 0x14095c65c @0x140695810 -- twin of
     base slot0 0x140694200 (43B, 8B delete) and chat slot0 0x140695640.
     Sole construction site: RIP-lea census (s57) finds exactly 1 lea
     ref to 0x140b7c070 (@0x14077dbef in 77d860) vs 95 lea refs to base
     vt 0x140b13308. Chat twin corroboration (s57 scan2): vt
     0x140aeace0 COL 0x140bde080 TD 0x140cd15c8
     ".?AUc_event_logic_to_game_chat_message@@" slot0 0x140695640
     slot1 0x140159b30. So the wire-13 text event is event-id 47
     carrying the interaction-result string as a "set interactable
     label" instruction to the logic queue.

  2. **7690f0 DECODED: `propagate_interactable_label_to_vehicle_subobjects`
     (579B single .pdata, containing()==self).** 5 E8 callers, 0 E9/qword
     (full-.text census s57): @0x1407679f9 (in 0x140767980),
     @0x140768eaa (in 0x140768d6c), @0x1407696aa (in 0x140769590),
     @0x14077c90e (in 0x14077c863), @0x14077db5a (77d860 wire-13 site:
     rcx=r15, rdx=rbx, r8=&[rsp+0x70] 16B temp built @0x14077db40-4f,
     gated [rbx+0x2168]!=0). Body: copy label16 (movsd+dword
     @0x140769113-121) to local [-0x28]; call 0x14053f3d0(rcx=[rcx]+0x64d0,
     rdx=body, r8=&local16) @0x140769132; branch on [body+0x288]:
     ==0 -> build str16 copy of temp (reserve 0x14017ca10 + memcpy
     0x1409a1120 @0x14076915f-17a), walk ptr-ring owner=[holder]
     {buf@+0x188 cap@+0x190 head@+0x194 count@+0x198} (divl index
     @0x1407691bf), call 0x1405bb760(rcx=elem+0x18,
     edx=u16[body+0x23a8], r8d=[[body+0x258]+0x468], r9=&str16)
     @0x140769214 per elem; !=0 -> jmp @0x14076923c clone loop with
     edx=[[body+0x258]+0x98] @0x140769288 and call 0x1405bb900 same
     args @0x140769303. True-E8 census (s57 scan2, in-.text targets
     only): 13 sites / 6 callees (17ca10 x4, 9a1120 x4, 9b6ac0 x2,
     53f3d0, 5bb760, 5bb900), 0 E9. Callees 53f3d0/5bb760/5bb900 have
     no SYMBOLS rows binary-wide (verified s57) -- left unclaimed for
     F/B. The two per-elem helpers are presumably the label-setters on
     the two vehicle-subobject kinds (B lane owns bodies).

  3. **544700 DECODED + s56 READING CORRECTED: `clear_vehicle_link_state`
     (362B / 7 contiguous .pdata fragments, head chunk 0x140544700..**
     **0x14054471e containing()==self).** 5 E8 callers, 0 E9/qword:
     @0x140540576 (in 0x140540513), @0x140729cf7 (in 0x140729bc0),
     @0x140745990 (in giant 0x1407425a0), @0x14077da3d (77d860),
     @0x1407832b7 (in 0x1407831c9). Fragment census (s57 scan2):
     7 chunks 0x140544700..0x14054486a (30+67+43+91+5+120+6B) with
     distinct unwind infos -- a multi-block function the head-only
     span missed (s56 "5 sites" typed-not-claimed note superseded).
     Body (dump e57_544700_full.txt): gate [body+0x28c]==5 else ret
     @0x140544706-10/864; if [body+0x2168]!=0 call
     0x14053f3d0(ring, body, &zero16) @0x14054473b (same first-call
     shape as 7690f0 but with a zeroed 16B temp -- clears the label);
     [body+0x28c]=0 @0x140544743; partner=[body+0x740]: if nonnull
     [p+0x7e0]=0, [p+0x728]=[body+0x728], if [body+0x728]==0 then
     [p+0x738]=0 @0x140544766-79; then walk 0x88-stride ring
     {[body]+0x748 buf,+0x750 cap,+0x754 head,+0x758 count}
     calling 0x1408bc210(&[body+0x748], elem) @0x1405447c3 +
     0x140545a60(rax, elem) @0x1405447ce per elem, free buf via
     0x1409b6ac0 @0x1405447fc + zero cap/head @0x140544801-16;
     partner2=[body+0x738]: [p2+0x730]=[body+0x730], if ==0 then
     [p2+0x740]=0 @0x140544822-35; tail zero [body+0x730/+0x740/
     +0x7e0/+0x728/+0x738] @0x14054483c-58. True-E8: 4 sites (53f3d0,
     8bc210, 545a60, 9b6ac0). This is the EXACT INVERSE of the s56
     77d860 attach writes ([rbx+0x28c]=5, +0x7e0/+0x728/+0x730/+0x740
     cross-links, free [rbx+0x748]) -- s56's "already-linked confirm"
     reading of the [rbx+0x28c]==5 branch was wrong (it UNLINKS);
     the SYMBOLS-E s56 77d860 line keeps the old wording (append-only
     record; this s57 entry is the correction). Both helpers call
     0x14053f3d0 first with the same ring address [holder]+0x64d0 --
     7690f0 with the real label, 544700 with zeros -- i.e. a
     set/clear-label pair over the same vehicle-link machinery.

- Proposed fixes: none applied (read-only; no patch proposed).
  Perf/bug notes for a human (no change without counts):
  (a) The 77d860 ==5 branch UNLINKS (544700) rather than confirms --
      recorded so a human does not misread a re-request as a no-op;
      behavior is consistent (toggle link), no bug claimed.
  (b) 7690f0's per-element str16 copies (reserve+memcpy per ring elem
      per call, @0x14076915f-17a + loop @0x1407691b0-21e) are
      allocation-heavy if called per-interact on large vehicles;
      counts unverified, no change proposed.
  Standing proposals unchanged (s13 sea-floor copy, s17-20 dims clamp,
  s24/s25 list0 alloc count 4), all pending human review.

- Exact next steps for the following session:
  1. PARKED (do not re-census, needs Ghidra/dynamic worker):
     host+0x12200 drain, body+0x238 consumer, entry+0x178 reader.
     hf+0xc8 CLOSED (s37/s38). body+0x510/+0x528 lifecycle CLOSED (s40).
     Cell install path CLOSED (s41). Tile scatter/create chain CLOSED (s42).
     Overlap scan 8e2570 CLOSED (s43+s44). Tile-grid wrappers + payload
     CLOSED (s45). Payload owner + codec tail CLOSED (s46).
     852eb0 remainder + factory table + getter census CLOSED (s47).
     Delegate helpers (66) + builders 22cf40/22f470 CLOSED (s48). Ctor
     21f920 + queue helpers + E-band slot0s CLOSED (s49). 852eb0-sender
     codec set + 22d250 + handler 783450 CLOSED (s50). Neighbouring slot0s
     221250/2212d0 + inventory makers 22fe80/22ff70/225020 + handler
     783690 CLOSED (s51). Slot0 221470 + wire5/8/11 census + handler
     779630 CLOSED (s52). Slot0 run + sync_item_slot + makers +
     editor dims trace CLOSED (s53). 779630 callees + wire48/51 shapes
     CLOSED (s54). Paired-find 52b130 (tags 186/187) CLOSED (s55).
     Formatter 751d70 (CORRECTED name) + handler 77d860 (wire 13) +
     c_event_logic_to_game base vt CLOSED (s56). Derived vt 0x140b7c070
     (c_event_logic_to_game_set_interactable_label, event-id 47) +
     helpers 7690f0 (propagate label) + 544700 (clear link state,
     CORRECTS s56 ==5 reading) CLOSED (s57). Do not re-open without
     new evidence.
  2. G/A/B/F handoffs outstanding (s30/s33/s34/s39/s41) unchanged --
     await responses. New s57 notes: wire-13 text event class named
     for F (derived vt + slot0/slot1 dumps e57_6957d0.txt /
     e57_3885c0.txt); 544700 unlinks on the 77d860 ==5 branch (F to
     confirm toggle semantics in PROGRESS-F); label pair
     53f3d0 + 5bb760/5bb900 unclaimed (no SYMBOLS rows; F/B to name
     with vehicle-body census). Coordinate sea-floor fix (s13) with
     G unchanged.
  3. Still open: 49bb80 containers beyond decoded reset/clear fragments
     (B lane); definition+0x58 (B); dims clamp (s17-20) and list0 alloc
     (s24/25) pending human review; editor flag byte [[editor+0xe38]]
     writers (B lane, s32). Optional small E-lane follow-ups if wanted:
     decode 751cf0 ctor neighbours in the sim-ctor cluster (D lane
     overlap -- coordinate first); census 0x14053f3d0 callers (the
     shared set/clear-label entry, 3 sites seen) if F wants it named;
     trace editor+0x1588 ctx writers (needs Ghidra field-xref -- B lane
     better placed, s53 parked). Restore PROGRESS-E sessions 1-12 if
     transcripts surface; keep appending (do not overwrite).

## 2026-12-09 16:54 UTC (session 58)

- What I looked at this session: FOCUS.md, ../GOAL.md, PROGRESS-E sessions
  56-57 (live file /root/stormworks-re/PROGRESS-E.md; sessions 1-12 still
  missing), SYMBOLS-E (647 lines pre-session) / TYPES-E tails,
  CONFLICTS.md / overrides.txt / REJECTED.txt (no rows for any s58
  address; grep verified). Took all three session-57 optional
  follow-ups: (a) census/decode shared entry 0x14053f3d0 (3 sites seen
  s57 -- now 7); (b) name its per-elem callees 0x1405bb760/0x1405bb900
  (six sit/unsit twins); (c) decode 751cf0 ctor neighbours (payload
  init identified via both callers). Editor+0x1588 ctx writers NOT
  taken (park stands, B/Ghidra lane). No Ghidra/REA per FOCUS; objdump
  + python/pefile (PhysicsWorks/scripts/progress.py parse_pe, full-.text
  raw rel32 E8/E9 census, .pdata fragment walk, RIP-lea/qword scans,
  MSVC RTTI COL/TD parse, literal decode) only. Binary SHA-256
  re-verified d854d69835917fc538e1a47216679729d26550ac96f94fead69109d8480c86e0.
  New scratch in /root/stormworks-re/worker-E/: e58_scan.py/_out.txt
  (census + fragments), e58_53f3d0_full.txt (758 lines),
  e58_5bb760.txt, e58_5bb900.txt, e58_5bb5c0.txt, e58_5bbaa0.txt,
  e58_5bbc40.txt, e58_5bbde0.txt, e58_5d3e00.txt, e58_5d3f80.txt,
  e58_769340.txt, e58_ctx_*.txt (5 caller windows), e58_751cf0_c1.txt,
  e58_7a2a80.txt, e58_37c4d0.txt, e58_symbols.txt, e58_types.txt.
  SYMBOLS-E/TYPES-E session-58 blocks appended (11 new SYMBOLS
  lines -> 658; every address containing()==self verified except
  slot1 0x14037c4d0 which has NO .pdata entry -- recorded as such).

- Concrete findings:

  1. **0x14053f3d0 DECODED: `apply_vehicle_link_label_and_pose`
     (3392B / 7 contiguous .pdata fragments, head chunk
     0x14053f3d0..0x14053f412 containing()==self).** 7 E8 callers,
     0 E9/qword/RIP-lea (full-.text census s58):
     @0x14053cd92 (in 0x14053cc90: rcx=r13, rdx=r14, r8=&[rsp+0x30]
     zeroed qword+dword), @0x14053e0dd (in 0x14053e000: lea
     -0x50(rbp) zeroed), @0x140540536 (in 0x1405404b0: lea
     +0x30(rsp) zeroed), @0x14054473b (in 544700: zero16, s57),
     @0x1405450df (in 0x140545070 [A scene_vehicle_teardown]:
     lea +0x20(rsp) zeroed, rdx=rbx), @0x1405453c9 (in
     0x140545250: lea +0x20(rsp) uninitialized-per-window,
     rdx=[r8+0x68] ring elem, followed by slot+0x98 vcall),
     @0x140769132 (in 7690f0: rcx=[holder]+0x64d0, rdx=body,
     r8=&local16 real label copy). SIX of seven pass a zeroed
     12B label temp -- this is the clear-label entry; only
     7690f0 passes the real label. Body (dump
     e58_53f3d0_full.txt): gate [body+0x2168]==0 -> early ret
     @0x14053f3f4-405 (je shared epilogue @0x1405400f7: cookie
     0x14095c3a0, add rsp 0x1d8). Branch [body+0x288]==0
     @0x14053f45f-6df: partner=[body+0x740] null -> tail-join;
     else grow elem via 0x1408bc210(&[partner+0x748])
     @0x14053f476 (rbx=new 0x88 record), fill from body: pos
     via 0x14017a3e0([rsp+0x40] scratch, [body+0x2168]->+0x58
     +0x18) @0x14053f496 -> rec+0x10/+0x18/+0x20
     @0x14053f49b-ae; if [[body+0x258]+0x47c]!=0 ->
     rec+4=[+0x468], +8=[+0x46c], +0x28(qword)=[+0x470],
     +0x30=[+0x478] @0x14053f4c2-f8 else if byte[+0x444]!=0 ->
     rec+0x54=[+0x440], +0x58=[body+0x68], +0x60=[body+0x70],
     +0x68=[body+0x78] @0x14053f503-20; rec+0x34/+0x38/+0x3c =
     label16 dwords @0x14053f524-41; rec+0x40/+0x44 =
     [body+0x2400/+0x2404] @0x14053f544-53; SECOND 17a3e0
     @0x14053f565 (same pos source, cvtpd2ps) -> rec+0x48/
     +0x4c/+0x50, rec[+0]=4 @0x14053f57c. Branch !=0
     @0x14053f59e-6da: head elem of body+0x748 ring
     (divl cap @0x14053f5b3, 0x88 stride @0x14053f5bb),
     [elem+0]!=4 -> skip @0x14053f5cc; else
     body+0x2400/+0x2404 <- elem+0x40/+0x44
     @0x14053f5da-e6, transform elem floats +0x48/+0x4c/
     +0x50 through [body+0x2168]->+0x58 matrix (mulsd chain
     @0x14053f615-67c) -> stack vec, vcall *0x128 on [body]
     @0x14053f693, elem+0x34/+0x38/+0x3c -> label16 buffer
     (writes arg3!) @0x14053f699-b2, then 8bc210-grow
     @0x14053f6c3 + 0x140545a60(rax,elem) @0x14053f6ce +
     8bc1a0 pop @0x14053f6da. COMMON TAIL @0x14053f6df:
     [body+0x6e8]=0x14 @0x14053f70b; pos2 from [body+0x478]
     (+0x78/+0x80/+0x88 doubles) -> [rsp+0x40], guarded 17a3e0-
     style transform via 0x140178d90 @0x14053f735 + float ops
     with 60.0f divisor (global 0x140bb4be8, bytes 00 00 70 42
     verified s58) -> world pos xmm11/12/10 @0x14053f888;
     3x 0x140175500 identity build @0x14053f899-a6, matrix
     rows overwritten from [body+0x2168]->+0x58 doubles
     (cvtpd2ps @0x14053f8ec-978), label16 floats (movss
     [r12+0/+4/+8] * 60.0f @0x14053f968-9a0 -- int bits
     REINTERPRETED as float; zero16 yields (0,0,0)) ->
     [rsp+0x30/+0x34/+0x38], call 0x1401a7320 (pose register)
     @0x14053f9a6 with rcx=rsi=ctx; 0x140294470
     ([body+0x2168],body) @0x14053f9b5; clear
     [body+0x2168]=0 @0x14053f9c4 (+0x2170 via 0x1401a67f0
     if nonzero @0x14053f9d0-d8); 0x1404dd180 twice
     (@0x14053f9f1/@0x14053fb4c result -> float math + second
     transform; dir/len normalize with 0.01f epsilon global
     0x140bb3dd8 comiss @0x14053fac8 + sqrt/div
     @0x14053faed-1a, fallback (1,0) @0x14053fb1f-35) ->
     0x1401752b0 @0x14053fc55; dir/len stored to
     body+0x23f8/+0x23fc/+0x2400/+0x2404 @0x14053fc75-96;
     0x1401a7d10/0x1401a7250 zero passes on [body+0x478]/
     [body+0x480] @0x14053fd03-51; 0x1404de4b0(body,&local)
     @0x14053fd60; if [body+0x28c]==2 -> partner via
     [body+0x2110] slot+0xf0 vcall @0x14053fda0 + same trio +
     [partner+0x6e8]=0x14 @0x14053fe6b; if ==7 -> slot+0xf8
     vcall @0x14053fe8c + 0x14017a4d0 test @0x14053ff20 +
     conditional writes [r15+0x68/+0x70/+0x78]=xmm11/12/10,
     [r15+0x3f8]=0x14 @0x14053ffba; tail zeroes
     [[body+0x258]+0x468/+0x470/+0x478/+0x440/+0x444]
     @0x140540007-3d, then if [[body+0x258]+0x128]==0 &&
     byte[body+0x2448]==0: [body+0x5a8]=1 @0x14054007a +
     zero passes + 0x1404e1a80 @0x1405400ea. True-E8 in-span:
     40 sites / 22 callees (1a7d10 x7, 1a7250 x7, 17a3e0 x2,
     8bc210 x2, 175500 x2, 4dd180 x2, 4de4b0 x2, 9db3e4 x2
     sqrtf, 1 others), 0 E9 + 2 indirect vcalls (*0x128,
     *0xf0, *0xf8). This is the shared set/clear-label entry
     F asked about: 7690f0 (real label) and 544700 (zero16)
     are the set/clear pair; five more clear sites (incl.
     A's scene_vehicle_teardown 0x140545070) reuse it. The
     [body+0x288]!=0 branch READS label16 back from the ring
     head -- i.e. 53f3d0 is simultaneously the pop/apply side.

  2. **SIT/UNSIT NOTIFY FAMILY NAMED (s57 callees resolved).**
     Six operand-identical twins (104 ops each, diff s58):
     0x1405bb5c0 notify_player_sit (404B, "onPlayerSit"
     @0x140b9f2f0 len 0xb cap 0xc, movzwl edx u16),
     0x1405bb760 notify_player_unsit (404B, "onPlayerUnsit"
     @0x140b9f340 len 0xd cap 0xe, movzwl -- dump
     e58_5bb760.txt), 0x1405bb900 notify_character_unsit
     (403B, "onCharacterUnsit" @0x140b9f320 len 0x10 cap
     0x11, mov edx full-32 -- dump e58_5bb900.txt),
     0x1405bbaa0 notify_character_sit (403B, "onCharacterSit"
     @0x140b9f380 len 0xe cap 0xf, mov full -- dump
     e58_5bbaa0.txt), 0x1405bbc40 notify_creature_unsit
     (403B, "onCreatureUnsit" @0x140b9f368 len 0xf cap 0x10,
     mov full -- dump e58_5bbc40.txt), 0x1405bbde0
     notify_creature_sit (403B, "onCreatureSit"
     @0x140b9f3b0 len 0xd cap 0xe, mov full -- dump
     e58_5bbde0.txt). All: vec arglist {type4 id@+0x98,
     type4 seatidx@+0x98, type2 str16-copy@+0xa0} via
     0x1408d5520 x3 / 0x14017ca10 / 0x1409a1120; [seat+0x80]
     = 0x140174e40() @0x1405bb7fe-803; dispatch
     0x1401e6070(seat,&name16,&vec) @0x1405bb84d; ret==0 ->
     [seat+0x78]=5 @0x1405bb8bd; 0x140174d60 @0x1405bb8b3;
     cleanup 0x1408d55f0 + label16 buffer FREED via
     0x1409b6ac0 with [r9+8]=0 @0x1405bb8cf-dc (consumes
     label16 -- callers must pass a fresh copy, which both
     7690f0 loops and the 5d3exx ring loops do).
     True-E8 in-span per twin: 17 sites / 8 callees
     (8d5520 x3, 17ca10 x3, 9a1120 x3, 174e40 x2, 9b6ac0 x3,
     1e6070, 174d60, 8d55f0), 0 E9. Census (s58):
     5bb5c0 E8 x2 (@0x1405d3dd7 in 0x1405d3d40,
     @0x140769468 in 0x140769340); 5bb760 E8 x2
     (@0x1405d3e97 in 0x1405d3e00, @0x140769214 in 7690f0);
     5bb900 E8 x2 (@0x1405d4015 in 0x1405d3f80,
     @0x140769303 in 7690f0); 5bbaa0 E8 x2
     (@0x1405d3f55 in 0x1405d3ec0, @0x140769554 in
     0x140769340); 5bbc40 E8 x1 (@0x1405d4195 in
     0x1405d4100); 5bbde0 E8 x1 (@0x1405d40d5 in
     0x1405d4040); 0 E9/qword/RIP-lea each. The 5d3exx
     callers are ring loops over a ptr-ring {buf@+0 cap@+8
     head@+0xc count@+0x10} (divl @0x1405d3e3e) building a
     FRESH label16 copy per elem (@0x1405d3e67-81) then
     rcx=elem+0x18 (@0x1405d3e93) -- dumps
     e58_5d3e00.txt / e58_5d3f80.txt. Sibling 0x140769340
     (unclaimed) calls 5bb5c0 + 5bbaa0 (sit side; dump
     e58_769340.txt) -- the sit twin of 7690f0. So the s57
     branch [body+0x288]==0 vs !=0 in 7690f0 is exactly
     player-vehicle vs character: 760 takes u16
     [body+0x23a8], 900 takes full [[body+0x258]+0x98].

  3. **751cf0 IDENTIFIED: tooltip-event payload init
     (`c_event_logic_to_game_update_interactable_tooltip::init_payload`,
     119B).** 2 E8 callers (@0x140751865 in 74f260,
     @0x1407a2c0d in sim ctor 0x1407a2a80), 0 E9/qword.
     Caller 1 (@0x140751841-65, dump e58_751cf0_c1.txt):
     alloc 0x38, vt store 0x140b13308 @0x140751854 OVERWRITTEN
     by 0x140b15750 @0x14075185e (COL 0x140bee780 sig=1, TD
     0x140cdf590 ".?AUc_event_logic_to_game_update_interactable_tooltip@@"
     pefile-verified s58), then 751cf0(&obj+8). Caller 2
     (@0x1407a2c06-0d, dump e58_7a2a80.txt): 751cf0(&[sim+
     0x2a38]) -- embedded instance, no alloc/vt store in
     window. Body (dump e56_751cf0.txt): word0=0, qwords
     +8/+0x10=0, str16 NUL via 17ca10/9a1120 from
     0x140ae18ee (empty cstr), dword+0x18=1, word+0x1c=0,
     byte+0x1e=0, dword+0x20=0, qword+0x24=0x42c80000
     (100.0f pair), ret payload. So the tooltip event
     (0x38 total) payload @+0x08 is a 0x30B struct {str16
     @+0x00, dword=1 @+0x18, word=0 @+0x1c, byte=0 @+0x1e,
     dword=0 @+0x20, floatpair 100.0 @+0x24}. Slot1
     0x14037c4d0 = mov eax,0x17; ret (event-id 23; bytes
     b8 17 00 00 00 c3 verified s58, NO .pdata entry) --
     twin of s57 slot1 0x1403885c0 (id 47). Slot0 =
     0x140794e80 (not decoded s58). True-E8 in-span: 2
     sites (17ca10, 9a1120). The sim-ctor embedded instance
     at sim+0x2a38 is the default tooltip state; 74f260's
     heap instance is the per-event one. F owns id-23
     semantics; E claims payload-init entry + vt data row.

- Proposed fixes: none applied (read-only; no patch proposed).
  Perf/bug notes for a human (no change without counts):
  (a) 53f3d0 runs its full common tail (two 4dd180 matrix
      evals, 1a7320 pose register, 7+7 zero passes) on EVERY
      clear -- including A's scene_vehicle_teardown path
      (@0x1405450df) -- and even when branch !=0 pops the
      ring head back into label16 (re-applying the stored
      label). If teardown with many linked vehicles calls
      this per vehicle, the 40-E8 body is allocation-light
      but matrix-heavy per call; counts unverified.
  (b) The sit/unsit twins each rebuild the event-name str16
      TWICE (reserve+memcpy @0x1405bb819-3c and again
      @0x1405bb877-9f into [rbp+0x30]) and free label16 --
      per-elem in 7690f0/769340/5d3exx loops with a fresh
      copy each iteration. Allocation-heavy if called
      per-seat per-frame; no dynamic counts, no change
      proposed.
  Standing proposals unchanged (s13 sea-floor copy, s17-20
  dims clamp, s24/s25 list0 alloc count 4), all pending
  human review.

- Exact next steps for the following session:
  1. PARKED (do not re-census, needs Ghidra/dynamic worker):
     host+0x12200 drain, body+0x238 consumer, entry+0x178 reader.
     hf+0xc8 CLOSED (s37/s38). body+0x510/+0x528 lifecycle
     CLOSED (s40). Cell install path CLOSED (s41). Tile
     scatter/create chain CLOSED (s42). Overlap scan 8e2570
     CLOSED (s43+s44). Tile-grid wrappers + payload CLOSED
     (s45). Payload owner + codec tail CLOSED (s46).
     852eb0 remainder + factory table + getter census
     CLOSED (s47). Delegate helpers (66) + builders
     22cf40/22f470 CLOSED (s48). Ctor 21f920 + queue helpers
     + E-band slot0s CLOSED (s49). 852eb0-sender codec set
     + 22d250 + handler 783450 CLOSED (s50). Neighbouring
     slot0s 221250/2212d0 + inventory makers
     22fe80/22ff70/225020 + handler 783690 CLOSED (s51).
     Slot0 221470 + wire5/8/11 census + handler 779630
     CLOSED (s52). Slot0 run + sync_item_slot + makers +
     editor dims trace CLOSED (s53). 779630 callees +
     wire48/51 shapes CLOSED (s54). Paired-find 52b130
     (tags 186/187) CLOSED (s55). Formatter 751d70
     (CORRECTED name) + handler 77d860 (wire 13) +
     c_event_logic_to_game base vt CLOSED (s56). Derived vt
     0x140b7c070 (set_interactable_label, id 47) + helpers
     7690f0/544700 CLOSED (s57). Shared entry 53f3d0 +
     sit/unsit notify family (6 twins) + tooltip payload
     751cf0 / vt 0x140b15750 (id 23) CLOSED (s58). Do not
     re-open without new evidence.
  2. G/A/B/F handoffs outstanding (s30/s33/s34/s39/s41)
     unchanged -- await responses. New s58 notes: 53f3d0 is
     the shared set/clear-label entry (7 sites; 6 clear,
     1 set in 7690f0; !=0 branch pops ring head back into
     label16 -- F to confirm re-apply semantics in
     PROGRESS-F); sit/unsit family named for F/B (player
     u16 id vs character/creature full id; label16 consumed
     per call; sibling sit-side 0x140769340 unclaimed);
     tooltip event id 23 payload named for F (vt
     0x140b15750, slot0 0x140794e80 undecoded). Coordinate
     sea-floor fix (s13) with G unchanged.
  3. Still open: 49bb80 containers beyond decoded
     reset/clear fragments (B lane); definition+0x58 (B);
     dims clamp (s17-20) and list0 alloc (s24/25) pending
     human review; editor flag byte [[editor+0xe38]]
     writers (B lane, s32). Optional small E-lane follow-ups
     if wanted: decode sibling 0x140769340 (sit-side twin
     of 7690f0) + ring-loop callers 0x1405d3d40/5d4100 if
     F/B want the sit path named; decode tooltip slot0
     0x140794e80 if F wants the id-23 dtor; trace
     editor+0x1588 ctx writers (needs Ghidra field-xref --
     B lane better placed, s53 parked). Restore
     PROGRESS-E sessions 1-12 if transcripts surface; keep
     appending (do not overwrite).


## 2026-12-09 16:57 UTC (session 59)

- What I looked at this session: FOCUS.md, ../GOAL.md, PROGRESS-E sessions 57-58
  (live file /root/stormworks-re/PROGRESS-E.md; sessions 1-12 still missing),
  SYMBOLS-E (658 lines pre-session) / TYPES-E tails, CONFLICTS.md /
  overrides.txt / REJECTED.txt (no rows for any s59 address except the
  known 0x14008fcf0 E-vs-F conflict, untouched). Took all three session-58
  optional E-lane follow-ups: (a) decode sibling 0x140769340 (sit-side
  twin of 7690f0) + its head callee 0x14053e000; (b) decode ring-loop
  callers 0x1405d3d40/5d3e00/5d3ec0/5d3f80/5d4040/5d4100; (c) decode
  tooltip slot0 0x140794e80. Also decoded the 769590 seat-scan driver
  and its five callees (53d950/540260/540430/544670 + 7690f0 reuse)
  since the 769590 census surfaced them, and appended the REJECTED-line
  correction for 0x140790f26 (last-line-wins). Editor+0x1588 ctx
  writers NOT taken (park stands, B/Ghidra lane). No Ghidra/REA per
  FOCUS; objdump + python/pefile (full-.text raw rel32 E8/E9 census,
  .pdata fragment walk, vt/COL/TD qword reads, float-bit verification)
  only. Binary SHA-256 re-verified
  d854d69835917fc538e1a47216679729d26550ac96f94fead69109d8480c86e0.
  New scratch in /root/stormworks-re/worker-E/: e59_scan.py/_out.txt
  (census + fragments + true-E8; one RVA-bug fix mid-session, recorded),
  e59_769340_full.txt, e59_769590_full.txt, e59_794e80.txt,
  e59_5d3d40.txt, e59_5d3e00.txt, e59_5d3ec0.txt, e59_5d3f80.txt,
  e59_5d4040.txt, e59_5d4100.txt, e59_53e000_head.txt (to 0x14053e500),
  e59_53d950_head.txt, e59_540260.txt, e59_540430.txt, e59_544670.txt,
  e59_ctx_* windows (7679f0/78483e/78869d/860fbf/77c7fb inline in scan
  notes), e59_symbols.txt, e59_types.txt. SYMBOLS-E/TYPES-E session-59
  blocks appended (16 new SYMBOLS lines -> 674; every NEW entry
  containing()==self verified programmatically except 0x140790f26,
  recorded as inside-0x140790850 case body by design).

- Concrete findings:

  1. **0x140769340 DECODED: `notify_vehicle_seated_and_propagate_sit_events`
     (587B single .pdata containing()==self).** 3 E8 callers
     (@0x140767c21 + @0x140768071 both in 0x140767980,
     @0x14077c7fb in 0x14077c490), 0 E9/qword/RIP-lea. Sit-side twin
     of s57 7690f0: head calls 0x14053e000([holder]+0x64d0, body)
     @0x140769371 (the APPLY-side partner of s58's 53f3d0);
     [body+0x288] gate @0x140769376-90 zeroes
     [holder+0x520]/[holder+0x538] + [holder+0x54c]=-1 when 0;
     loop A (player): ptr-ring {[holder]+0x188/+0x190/+0x194/+0x198},
     id=u16[body+0x23a8] (movzwl @0x1407693e7), seat idx from stack
     [rbp+0x60], per-elem fresh EMPTY str16 (buf from 0x140ae18ee,
     first byte 0x00 verified s59) -> 0x1405bb5c0 @0x140769468;
     loop B (character): id=[[body+0x258]+0x98] full ->
     0x1405bbaa0 @0x140769554. Seated-entry caller @0x14077c7fb:
     r8 = slot+0x98 vcall result, [rsp+0x20]=[rbx+0x178],
     gated [rbp+0x2168]==0 @0x14077c7db-e3 (mirror of s56
     77d860's @0x14077db5a [rbx+0x2168]!=0 unsit gate).
     True-E8 (objdump span): 14 sites/8 callees (53e000, 17ca10 x4,
     9a1120 x4, 9b6ac0 x2, 5bb5c0, 5bbaa0).

  2. **0x14053e000 IDENTIFIED (head only): `apply_vehicle_link_state`
     (5061B / 11 fragments, sole E8 caller 769340 @0x140769371).**
     Gates r8==0&&r9==0 @0x14053e034-3c; [body+0x6e8]=0x14
     @0x14053e0be; [body+0x2168]!=0 -> s58's 53f3d0(ctx, body,
     &zero12) @0x14053e0ca-dd (CLEAR-FIRST: so 53e000 = clear then
     re-apply, the set counterpart of 53f3d0's pop/re-apply);
     [body+0x2100]!=0 -> 53d950 @0x14053e0ec-f2. Partner fill into
     [[body+0x258]]: +0x470/+0x478/+0x468/+0x46c + byte+0x47c=1
     @0x14053e15e-83 (ring-search for partner idx) or fallback
     +0x440/byte+0x444=1 @0x14053e199-a6; [body+0x2168]=rsi
     (new link ptr) @0x14053e1ad-b4; [body+0x720]>0 -> zero +
     0x1401a8aa0(ctx, [body+0x5e0], temp{-0.64f @0x140bb5058})
     @0x14053e1d3-f5 (bits 0xbf23d70a verified). Pose: 1a7d10
     w/ [link+0x58] + 1.0f @0x140bb434c @0x14053e202-13;
     +0x28c==2 slot+0xf0 chain / ==7 slot+0xf8 chain
     @0x14053e21b-93 (same shape as 53f3d0's tail). Tail
     @0x14053f381-99: [rbx+0x58/60/68]=[body+0x68/70/78], [rbx]=3.
     Middle matrix compose (0x14053e296..0x14053f3a7) NOT decoded.

  3. **0x140794e80 DECODED: tooltip slot0 `scalar_deleting_destructor`
     (102B, qword x1 @vt 0x140b15750, 0 E8/E9).** Frees [this+0x10]
     via 9b6ac0 @0x140794ea2-ab, zeroes [this+0x18] @0x140794eb2,
     restores base vt 0x140b13308 @0x140794eb6-bd, sized-delete
     0x38 when flags&1 @0x140794ec0-ce (corroborates s58 0x38
     alloc). **LAYOUT CONTRADICTION vs s57 twin (flagged for F):**
     s57 slot0 0x1406957d0 (re-verified s59) frees [this+0x08] /
     zeroes [this+0x10]; tooltip frees one qword higher. s58's
     751cf0 puts str16 buf at payload+8 (=obj+0x10) with
     word@payload+0 + qwords@+8/+0x10 before it -- slot0 is
     CONSISTENT with buf@obj+0x10/len@obj+0x18, meaning s58's
     payload-relative offsets (+0x18=1 etc.) may be shifted by
     the two leading qwords. F to reconcile id-23 layout; E
     claims slot0 entry only. vt/COL/TD re-verified s59:
     COL 0x140bee780 sig=1, TD 0x140cdf590
     ".?AUc_event_logic_to_game_update_interactable_tooltip@@".

  4. **0x140769590 DECODED: `vehicle_seat_scan_and_apply_link_state`
     (383B).** 3 E8 callers (@0x14078483e in 783f30, @0x14078869d
     in 787fb0 -- both ring loops with edx=dword-ring elem --
     @0x140860fbf in dispatcher 0x14085f6a0 with edx=[rax+0x10]).
     Loops {[holder]+0x6380/+0x6388/+0x638c/+0x6390}, gate
     [elem+8]==1, five (byte,dword) seat tests
     {+0x464/+0x450, +0x47c/+0x468, +0x494/+0x480, +0x4ac/+0x498,
     +0x4c4/+0x4b0}==query. Hit body chain (rbx=[*[elem+0x90]]):
     +0x2100!=0 -> 53d950; +0x2168!=0 -> 7690f0(holder, rbx,
     &{0, 0x41200000, 0}) @0x14076968e-aa -- NOTE the middle
     dword 0x41200000 (10.0f bits), NOT zero16 (corrects any
     zero-temp assumption from s58's caller windows; this site
     was not among s58's seven 53f3d0 sites but feeds 7690f0);
     +0x2178!=0 -> 540260; +0x2180!=0 -> 540430;
     +0x4098!=0 -> 544670. True-E8: 5 sites/5 callees.
     Callees (all NEW s59, all containing()==self):
     53d950 `disconnect_vehicle_link_and_clear_slot` (1698B/9
     frags, E8 x8 + E9 x1 @0x14076a200: zeroes [body+0x2100]
     subobj +0x1568..+0x15ca, tail zeroes
     [[body+0x258]+0x450/458/460/464] + byte[body+0x240f],
     final gate -> word[body+0x5a8]=1 + zero passes + 4e1a80);
     540260 `clear_vehicle_link_slot_2178` (125B, E8 x7:
     zeroes [[body+0x258]+0x498/4a0/4a8/byte4ac], 3d2740,
     clears +0x2178/byte+0x262); 540430 twin at +0x2180/+0x263
     (E8 x7); 544670 `clear_vehicle_link_holders` (137B,
     E8 x2: clears [body+0x4098] holder pair, sets
     [[body+0x258]+0x4ec/4f0]=-1; rcx NEVER read -- 769590's
     [holder]+0x64d0 arg is dead).

  5. **5d3d40..5d4100 DECODED: `notify_all_seats_*` wrapper family
     (six, 189/187B singles, 56 ops each).** Ring
     {buf@+0, cap@+8, head@+0xc, count@+0x10}; per elem: fresh
     str16 copy of r9 label16 (17ca10 reserve + 9a1120 memcpy),
     rcx=elem+0x18, r8d=seat idx, edx=id, r9=&copy -> twin
     (consumes copy). Player pair truncates edx (movzx):
     5d3d40 sit->5bb5c0 (E8 x2: 767980, 77bd80), 5d3e00
     unsit->5bb760 (E8 x6: 765ca0, 77c200, 77d4c0, 7818f0,
     781df0, 782370). Character pair full edx:
     5d3ec0 sit->5bbaa0 (E8 x2), 5d3f80 unsit->5bb900 (E8 x6,
     same six sites as 5d3e00). Creature pair full edx:
     5d4040 sit->5bbde0 (E8 x2: 769710, 77bd80), 5d4100
     unsit->5bbc40 (E8 x2: 77c200, 77d4c0). Ops-diff vs
     5d3d40 verified s59: only id-trunc + callee + branch
     targets differ. True-E8 per wrapper: 3 sites
     (17ca10, 9a1120, twin). (An early draft "corrected
     prototype" for 5d3f80 was WRONG -- head re-verified
     s59: r15=r9, ebp=r8d, r12d=edx full, same map as
     5d3ec0; draft discarded before append.)

  6. **REJECTED line 383 fixed (append-only).** SYMBOLS-E.txt:383
     (0x140790f26 `dispatch_game_to_logic_event_type45_enqueue_damage`)
     remains rejected (inside 0x140790850 -- verified s59:
     containing(0x140790f26)==0x140790850). Appended a
     last-line-wins correction at the new tail re-asserting
     the s29 line (`dispatch_game_to_logic_event`, G name);
     the original line is NOT edited/deleted per GOAL format.
     Next check-in should clear it; if it persists, the
     checker may need the old line removed by the maintainer.

- Proposed fixes: none applied (read-only; no patch proposed).
  Perf/bug notes for a human (no change without counts):
  (a) 769340/769590/5d3exx sit-notify paths rebuild empty/label
      str16 copies per ring elem (17ca10+9a1120 x2 per elem in
      769340 loops, x1 in wrappers) and hand the copy to twins
      that FREE it (s58). If called per-seat per-frame this is
      allocation churn; counts unverified (callers are
      seat-scan/link paths, not per-frame ticks AFAIK).
  (b) Tooltip slot0 free-offset question (finding 3): if F
      confirms s58's payload offsets, slot0 freeing
      [this+0x10] as ptr while 751cf0 stores len there would
      be a heap-corruption-shaped bug; more likely s58's
      offsets are shifted (slot0 consistent). NO patch
      proposed -- needs F's layout reconciliation first.
  Standing proposals unchanged (s13 sea-floor copy, s17-20
  dims clamp, s24/s25 list0 alloc count 4), all pending
  human review.

- Exact next steps for the following session:
  1. PARKED (do not re-census, needs Ghidra/dynamic worker):
     host+0x12200 drain, body+0x238 consumer, entry+0x178 reader.
     hf+0xc8 CLOSED (s37/s38). body+0x510/+0x528 lifecycle
     CLOSED (s40). Cell install path CLOSED (s41). Tile
     scatter/create chain CLOSED (s42). Overlap scan 8e2570
     CLOSED (s43+s44). Tile-grid wrappers + payload CLOSED
     (s45). Payload owner + codec tail CLOSED (s46).
     852eb0 remainder + factory table + getter census
     CLOSED (s47). Delegate helpers (66) + builders
     22cf40/22f470 CLOSED (s48). Ctor 21f920 + queue helpers
     + E-band slot0s CLOSED (s49). 852eb0-sender codec set
     + 22d250 + handler 783450 CLOSED (s50). Neighbouring
     slot0s 221250/2212d0 + inventory makers
     22fe80/22ff70/225020 + handler 783690 CLOSED (s51).
     Slot0 221470 + wire5/8/11 census + handler 779630
     CLOSED (s52). Slot0 run + sync_item_slot + makers +
     editor dims trace CLOSED (s53). 779630 callees +
     wire48/51 shapes CLOSED (s54). Paired-find 52b130
     (tags 186/187) CLOSED (s55). Formatter 751d70
     (CORRECTED name) + handler 77d860 (wire 13) +
     c_event_logic_to_game base vt CLOSED (s56). Derived vt
     0x140b7c070 (set_interactable_label, id 47) + helpers
     7690f0/544700 CLOSED (s57). Shared entry 53f3d0 +
     sit/unsit notify family (6 twins) + tooltip payload
     751cf0 / vt 0x140b15750 (id 23) CLOSED (s58). Sit-side
     sibling 769340 + apply-side 53e000 (head) + seat-scan
     driver 769590 + helpers 53d950/540260/540430/544670 +
     ring wrappers 5d3d40..5d4100 + tooltip slot0 794e80
     CLOSED (s59). Do not re-open without new evidence.
  2. G/A/B/F handoffs outstanding (s30/s33/s34/s39/s41)
     unchanged -- await responses. New s59 notes: 53e000 is
     the apply (set) counterpart of 53f3d0 (clear-first then
     re-link; F/B to confirm + decode middle matrix);
     769590's 7690f0 call passes {0,0x41200000,0} not zero16
     (F to note in label semantics); tooltip slot0 free
     offset vs s58 payload offsets -- F to reconcile (see
     finding 3; potential shifted-by-8 layout, NOT a claimed
     bug); REJECTED 790f26 correction appended last-wins.
     Coordinate sea-floor fix (s13) with G unchanged.
  3. Still open: 49bb80 containers beyond decoded
     reset/clear fragments (B lane); definition+0x58 (B);
     dims clamp (s17-20) and list0 alloc (s24/25) pending
     human review; editor flag byte [[editor+0xe38]]
     writers (B lane, s32). Optional small E-lane follow-ups
     if wanted: decode 53e000 middle (matrix compose
     0x14053e296..0x14053f3a7) + 53d950 middle if F/B want
     the apply/disconnect bodies named; census 769710/
     7699c0/769f20 neighbours of 769590 if wanted (769f20
     tail-calls 53d950 E9 @0x14076a200); trace
     editor+0x1588 ctx writers (needs Ghidra field-xref --
     B lane better placed, s53 parked). Restore
     PROGRESS-E sessions 1-12 if transcripts surface; keep
     appending (do not overwrite).

## 2026-12-09 17:01 UTC (session 60)

- What I looked at this session: FOCUS.md, ../GOAL.md, PROGRESS-E sessions
  13-59 (live file /root/stormworks-re/PROGRESS-E.md; sessions 1-12 still
  missing; in-dir worker-E/PROGRESS-E.md still absent), SYMBOLS-E (674
  lines pre-session) / TYPES-E tails, CONFLICTS.md / overrides.txt /
  REJECTED.txt (no rows for any s60 address except the known
  0x14008fcf0 E-vs-F conflict, untouched; REJECTED still only the
  SYMBOLS-E.txt:383 stale line long-fixed s29/s59). Took the three
  session-59 optional E-lane follow-ups: (a) decode 53e000 middle
  (0x14053e296..0x14053f3a7); (b) decode 53d950 middle
  (0x14053da17..0x14053de80); (c) census neighbours
  769710/7699c0/769f20 of 769590 (+ their callees to the extent needed
  to name the entries). Editor+0x1588 ctx writers NOT taken (park
  stands, B/Ghidra lane). No Ghidra/REA per FOCUS; objdump +
  python/pefile (full-.text raw rel32 E8/E9 census, .pdata fragment
  walk via fm.containing(), MSVC RTTI COL/TD parse, float/double bit
  verification of every global cited) only. Binary SHA-256 re-verified
  d854d69835917fc538e1a47216679729d26550ac96f94fead69109d8480c86e0.
  New scratch in /root/stormworks-re/worker-E/: e60_scan.py,
  e60_53e000_full.txt, e60_53d950_full.txt, e60_769710.txt,
  e60_7699c0.txt, e60_769f20.txt, e60_symbols.txt (appended to
  SYMBOLS-E verbatim after cleanup; TYPES-E s60 block appended).
  SYMBOLS-E/TYPES-E session-60 blocks appended (9 new lines + 2
  correction lines -> 684 total; every address containing()==self
  verified except 0x14037c070 which has NO .pdata entry -- recorded
  as such; 0x140695860 containing()==self size 111 verified).

- Concrete findings:

  1. **0x14053e000 MIDDLE DECODED: pose composition only
     (861 ops, closes s59 "middle NOT decoded").** After the s59 head
     (clear-first 53f3d0 @0x14053e0dd, disconnect 53d950 @0x14053e0f2,
     partner fill into [[body+0x258]], [body+0x2168]=rsi @0x14053e1b4,
     +0x720>0 -> 1a8aa0 with -0.64f temp @0x140bb5058, pose-zero
     1a7d10 @0x14053e213, slot+0xf0/+0xf8 chains with [p+0x6e8]=0x14 /
     [p+0x3f8]=0x14), the middle builds a local pose at
     &[rbp+0x120]: local angle from [body+0x2400]/[body+0x2404] via
     float sin/cos (0x1409d8b80 x10 / 0x1409dac20 x5 -- bodies heads
     verified s60: both cvtss2sd + PI 0x3fe921fb54442d18 range
     reduction, MSVC sinf/cosf pair) into three 1773a0 matrix
     composes (175500 vec3-zero x10) seeded by (a) link matrix
     [rsi+0x58]=r12 4x4 double at +0x18..+0x68, (b) yaw/pitch from
     body+0x2400/2404 (sin/cos @0x14053ef5d/680/dd8/ee8), (c)
     identity-anchored trig rotations PI@0x140bb4830 (comiss gate
     @0x14053e3d6), PI/2@0x140bb44f8, -PI/2@0x140bb51c4, diagonal
     0x3f800000 (1.0f). Translation: [rsi] doubles +0x00/+0x08/+0x10
     (+0x18) @0x14053e2b9-c5 scaled by 0.5 [0x140bb4580] (bytes
     000000000000e03f verified s60), combined with [body+0x478] chain
     pos ([rbx+0x78/+0x80/+0x88] @0x14053edd5-e5) through the r12
     matrix + stack world vec, DIVIDED by 60.0f [0x140bb4be8]
     @0x14053eed3-ef0 (53f3d0 tail MULTIPLIED label16 bits by 60;
     53e000 divides -- opposite direction, both verified). Tail
     @0x14053f1e2: 2x 2a6f90(body,ctx,&pose) @0x14053f1b6/ef (second
     gated on r13 from the body+0x28c==2 slot+0xf0 chain), 1a66a0
     register @0x14053f219 ([body+0x2170]=rax @0x14053f21e) with
     1a84f0/1a85b0 postures @0x14053f247/25e (args from [rsi+0x60]*0.5f
     [0x140bb413c] + sign-mask [0x140bb6380] xorps), then ring push
     onto [rsi+0x68] ring (grow 8e2260 @0x14053f2a3, div-mod slot
     store of rdi) and partner record append type 3 (NOT 4) via
     8bc210 @0x14053f2ec + 17a3e0 pos copy @0x14053f30b ->
     rec+0x10/18/20; [[body+0x258]] gates fill rec+4/+8/+0x28/+0x30
     (byte+0x47c path) or rec+0x54/+0x58/+0x60/+0x68 (byte+0x444
     path) @0x14053f327-99, [rec]=3 @0x14053f399. No new callees
     beyond sin/cos + matrix helpers. The s59 "middle matrix compose
     @0x14053e296..0x14053f3a7 NOT decoded" note is superseded.

  2. **0x14053d950 MIDDLE DECODED: pose teardown (208 ops, 6 callees
     + 2 indirect *%r12, closes s59).** Builds world offset from
     subobj voxel ints [r15+0x18/+0x1c/+0x20] (cvtdq2ps x3
     @0x14053da38-7a) *0.25f [0x140bb403c] (bytes 0000803e verified
     s60) minus [rax+0x720/+0x724/+0x728] (rax=[r15+0x28]), transforms
     through rcx=[rax+0x718] 4x4 double matrix (+0x18..+0x68) plus
     [rcx+0x98/+0x9c/+0xa0/+0xa4/+0xa8/+0xac] offsets -> stack vec
     [rsp+0x20/+0x24/+0x28] @0x14053db41-60. Conditional: if
     [r15+0x158]!=0 -> 1a6280(ctx) @0x14053db70 + [r15+0x158]=0
     @0x14053db75; gate [body+0x20f8] @0x14053db7c. [body+0x480] pos
     block @0x14053db89: [+0x78/+0x80/+0x88] + y-2.0f [0x140bb4568]
     (bytes c0000000ccccdc3f verified s60); if subobj live:
     [body+0x270]=[body+0x26c], bytes[body+0x264]=1/[body+0x261]=1
     @0x14053dbfe-01, 4e1a80(body,ctx) @0x14053dc08, then
     [body+0x2468]->[body+0x246c]/[body+0x2478], [body+0x2470]=0,
     [body+0x247c]=0.0f (subss xmm0,xmm0), [body+0x268]=1.0f.
     /60.0f scaling @0x14053dc42-5e; [[r15+0x58]+0x7f8]==4 ->
     x+0.4 [0x140bb4558] (bytes 9a9999999999d93f verified s60)
     @0x14053dc70. Byte global 0x140cef64f cmp @0x14053dc82 selects:
     ==0 -> slot+0x138 identity (175500 x3) + indirect *%r12
     (= [body vt]+0x138 @0x14053dcbd) @0x14053dcf9, pos*0.75
     [0x140bb45e0] (double 000000000000e83f verified s60) + stack vec
     -> 4de120(body,ctx,&vec) @0x14053dd2f; !=0 -> same identity +
     pos+[body+0x480] -> 4dd890(body,ctx,&vec) @0x14053ddcb (unless
     [[body+0x258]+0x128]==0 && byte[body+0x2448]==0 skips @
     0x14053dd39-50). Tail-zero (all paths @0x14053de03):
     word[sub+0x1614]=0xffff, [sub+0x148]=0, dword[sub+0x1618]=-1,
     byte[body+0x274]=0, [[body+0x24d8]+0x6c]=0 if live,
     [body+0x2100]=0, [body+0x28c]=0, [body+0x288]==0 ->
     byte[body+0x2408]=0, 4df340(body,ctx,r8b=1) @0x14053de7f; then
     global-byte gate -> 1a7180 x3 on [body+0x478/+0x480/+0x488]
     @0x14053deba-ee. Re-trace note (s60, recorded so nobody repeats
     the misread): the je @0x14053db67 tail-jump is taken ONLY when
     [r15+0x158]==0 -- it is NOT a branch taken on the 1a6280 path;
     CF is live across the middle (subss chain @0x14053db37). True-E8
     in-span: 16 sites/10 callees (1a7180 x3, 4e1a80 x2, 175500 x2,
     1a7d10 x2, 1a7250 x2, 1a6280, 4de120, 4dd890, 4df340, 95c3a0) +
     2 indirect *%r12. The s59 "[body+0x2100] sub-object clear ...
     middle NOT decoded" note is superseded.

  3. **0x140769710 DECODED: `creature_sit_placement_gate` (685B).**
     Sole E8 @0x140764430 in 0x1407632d0 (rtcs: rcx=r15, r8=r14 @
     0x14076442a-30; caller then tests [r14+0x3c8]==0xa). rbx=
     [body+0x210]. Gates: byte[rbx+0x43c]==0 && [body+0x358]!=0 ->
     543f20([holder]+0x64d0, body) @0x140769751-5b;
     byte[rbx+0x464]==0 && [body+0x460]!=0 ->
     541bf0([holder]+0x64d0, body) @0x140769780. [rbx+0x43c]!=0 &&
     [body+0x358]==0: binary search ptr-ring {[holder]+0x6380 buf,
     +0x6388 cap, +0x638c head, +0x6390 count} (div @0x1407697f5) for
     [elem+0x98]==[rbx+0x438]; hit -> [[elem+0x90]+0x18]!=0 ->
     542640(ring+0x64d0, body) @0x140769837-41. [rbx+0x464]!=0 &&
     [body+0x460]==0: linear scan dword-ring {[holder]+0x4cb0 buf,
     +0x4cb8 cap, +0x4cbc head, +0x4cc0 count} (divl @0x14076988a)
     for [elem+4]==[rbx+0x450]; hit requires [elem+0x10]==5
     @0x1407698b0; r8=[elem+8]; ecx=[rbx+0x454] < [r8+0x10] ->
     idx=([r8+0xc]+ecx)%[r8+8] (divl @0x1407698d6), obj=[r8][idx];
     vec {[rbx+0x458] double->[rsp+0x20], [rbx+0x460] dword->
     [rsp+0x28]} -> 4aca40(obj,&vec) @0x1407698fe; obj2=[rax];
     slot+0x50 vcall x2 @0x14076991e/92c (result r14, null-gated);
     540e60([holder]+0x64d0, body, r8=rax) @0x140769941-47 (test al
     je skip @0x14076994c); slot+0x2a0 vcall on r14 (rdx=&vec) @
     0x14076995e; then 5d4040 notify_all_seats_creature_sit(
     rcx=[holder]+0x188, edx=[body+0x210]+0x98, r8d=[elem+4],
     r9=rax) @0x140769965-80 -- the s59 wrapper's second caller
     (s59 recorded "E8 x2: 769710, 77bd80" -- corroborated).
     Tail frees vec buf [rsp+0x20] via 9b6ac0 if nonzero
     @0x140769990. Callees 543f20/541bf0/542640/540e60 have NO
     SYMBOLS rows binary-wide (grep s60) -- left unclaimed for B/F.

  4. **0x1407699c0 DECODED: `build_character_skin_or_avatar_labels`
     (709B).** E8 x2: @0x140769d41 in D's 0x140769c90
     (c_scene_character_skin_or_avatar_update, SYMBOLS-D:263) +
     @0x140790b75 in dispatcher 0x140790850 -- CORROBORATES D's
     s59 note ("calls 0x1407699c0 @0x140769d41"). Args: rcx holder
     saved [rsp+8] (body reads rdx ctx; rcx unused in decoded body),
     rdx=ctx (r14), r8b flag (r15), r9=out-byte ptr (spilled
     [rsp+0x20]), stack arg @[rbp+0x58]=out str16 (rbx). Body: init
     out NUL via 17ca10/9a1120 from 0x140ae18ee @0x1407699f1-a16;
     loop i<8: 34bad0(ctx,&tmp20,eax=i,r9b=flag) @0x140769a22-30 ->
     tmp at [-0x20]; if len!=0 append (sep word 0x000a written when
     esi!=0 @0x140769a55) + memcpy; free tmp @0x140769a97. Then
     34c1d0(ctx,&tmp16,r8b=flag) @0x140769ab6 -> tmp at [-0x10];
     append-if-nonempty (sep @0x140769ae0); then loop i<0x30 (48):
     34c390(ctx,&tmp20,eax=i,r9b=flag) @0x140769b2f ->
     append-if-nonempty (sep @0x140769b54). Then slot+0x2a0 vcall
     on [ctx] (rcx=r14) @0x140769bb4 -> rax label obj; copy
     {buf=[rax], len=[rax+8]} into out via 17ca10/9a1120 @
     0x140769bc7-e3; [*out_flag] = any nonempty
     [ctx+0x11a8+i*0x10] (i<8) || [ctx+0x1228+i*0x10] (i<48) ||
     [ctx+0x1528]!=0 (setne @0x140769c00-4f). Callees
     34bad0/34c1d0/34c390 have NO SYMBOLS rows (grep s60).

  5. **0x140769f20 DECODED: `handle_vehicle_wardrobe_leave_and_
     pilot_labels` (741B) + TWO event classes named.** Sole E8
     @0x14077c3b8 in 0x14077c200 (rcx=r14 rdx=r12 r8=rsi r9=
     [rsp+0x80] @0x14077c3a7-b8). rsi=r8 body, rdi=rdx ctx. Gates:
     [body+0x28c]==1 @0x140769f4a && [body+0x2100]!=0 @0x140769f58;
     if [[body+0x2100]+0x158]!=0: the [body+0x23f8/23fc]->
     [body+0x2400/2404] memcpy @0x140769fc5-da runs only down the
     long negated-predicate chain ([body+0x458]==0, [body+0x450]
     equal-2f8-fallthrough @0x140769f95, byte[body+0x43c]==0,
     [body+0x458] differs from all of [+0x390/+0x398/+0x3a0/+0x3a8]
     @0x140769fa1-c3) -- recorded precisely in the SYMBOLS-E s60
     correction line (do not re-read the first-pass "any-of"
     wording). Then [body+0x288]==0 && byte[body+0x2448]!=0
     @0x140769fe1-ff7 else tail-jmp 53d950. Main:
     byte[body+0x274]=0 @0x140769ffd; if [body+0x24d8]!=0:
     dword[[body+0x24d8]+0x6c]=0 @0x14076a014 + 92bde0(that,
     &zero16) @0x14076a02b; alloc 0x20, vt
     c_client_to_server_request_leave_wardrobe (0x140b4d3e8,
     COL 0x140bda3e8 TD 0x140cd01c0 verified s60, [obj+8]=0x17
     @0x14076a040, str16 @+0x10 via 17b3c0 blob-copy of temp)
     enqueued via 236ed0(rcx=[ctx+0x340], obj) @0x14076a070;
     SECOND alloc 0x30, base vt overwritten by
     c_event_logic_to_game_update_pilot_seat_labels (0x140b87a88,
     COL 0x140be5dd0 TD 0x140cde000 verified s60) @0x14076a10e-1f,
     payload two str16 @+0x10/+0x20 (17b550 init + temp copies
     @0x14076a163/18f), enqueued via 236ed0(rcx=[rbp+0x58], obj)
     @0x14076a1a2-aa. Tail ALWAYS: jmp 53d950
     ([[holder]+0x64d0], body) @0x14076a1e6-200. Slot identities
     (s60 pefile + objdump): pilot vt slot0 0x140695860 (111B,
     frees [this+0x20] then [this+0x10], zeroes +0x28/+0x18,
     sized-delete 0x30 -- BOTH payload strings freed, internally
     consistent with the 769f20 two-str16 write; contrast tooltip
     slot0 794e80 which frees [this+0x10] only -- s59 offset note
     stands for F, pilot twin is the unambiguous reference); slot1
     0x14037c070 = mov eax,0x16; ret (event-id 22, bytes
     b816000000c3 verified, NO .pdata). Leave-wardrobe vt
     0x140b4d3e8 slot0 0x140220e70; slot1 qword is ASCII
     "urvivor_female_nurse.anim" (not code -- 1-slot class or
     RTTI-adjacent data; F to name deeper layout). [obj+8]=0x17
     (23) in the leave-wardrobe alloc coincides numerically with
     the tooltip event-id 23 -- NOT claimed as its event-id.

- Proposed fixes: none applied (read-only; no patch proposed).
  Perf/bug notes for a human (no change without counts):
  (a) 53e000 middle runs 10x sinf/cosf + 8x 1773a0 composes + ~860
      ops of float/double churn per apply, and it is the SOLE-
      caller sit path (769340). If seat-link apply is per-interact
      this is fine; if per-frame on linked vehicles it profiles
      hot -- counts unverified (no dynamic data).
  (b) 53d950 middle's absolute-position apply (slot+0x138 identity
      + 4de120/4dd890) runs on every disconnect incl. teardown
      (A's 545070) -- matrix-light, no allocs; not flagged.
  Standing proposals unchanged (s13 sea-floor copy, s17-20 dims
  clamp, s24/s25 list0 alloc count 4), all pending human review.

- Exact next steps for the following session:
  1. PARKED (do not re-census, needs Ghidra/dynamic worker):
     host+0x12200 drain, body+0x238 consumer, entry+0x178 reader.
     hf+0xc8 CLOSED (s37/s38). body+0x510/+0x528 lifecycle
     CLOSED (s40). Cell install path CLOSED (s41). Tile
     scatter/create chain CLOSED (s42). Overlap scan 8e2570
     CLOSED (s43+s44). Tile-grid wrappers + payload CLOSED
     (s45). Payload owner + codec tail CLOSED (s46).
     852eb0 remainder + factory table + getter census
     CLOSED (s47). Delegate helpers (66) + builders
     22cf40/22f470 CLOSED (s48). Ctor 21f920 + queue helpers
     + E-band slot0s CLOSED (s49). 852eb0-sender codec set
     + 22d250 + handler 783450 CLOSED (s50). Neighbouring
     slot0s 221250/2212d0 + inventory makers
     22fe80/22ff70/225020 + handler 783690 CLOSED (s51).
     Slot0 221470 + wire5/8/11 census + handler 779630
     CLOSED (s52). Slot0 run + sync_item_slot + makers +
     editor dims trace CLOSED (s53). 779630 callees +
     wire48/51 shapes CLOSED (s54). Paired-find 52b130
     (tags 186/187) CLOSED (s55). Formatter 751d70
     (CORRECTED name) + handler 77d860 (wire 13) +
     c_event_logic_to_game base vt CLOSED (s56). Derived vt
     0x140b7c070 (set_interactable_label, id 47) + helpers
     7690f0/544700 CLOSED (s57). Shared entry 53f3d0 +
     sit/unsit notify family (6 twins) + tooltip payload
     751cf0 / vt 0x140b15750 (id 23) CLOSED (s58). Sit-side
     sibling 769340 + apply-side 53e000 (head) + seat-scan
     driver 769590 + helpers 53d950/540260/540430/544670 +
     ring wrappers 5d3d40..5d4100 + tooltip slot0 794e80
     CLOSED (s59). Apply middle 53e000 (FULL) + disconnect
     middle 53d950 (FULL) + neighbours 769710/7699c0/769f20 +
     pilot-seat-labels vt (id 22) + leave-wardrobe vt
     CLOSED (s60). Do not re-open without new evidence.
  2. G/A/B/F handoffs outstanding (s30/s33/s34/s39/s41)
     unchanged -- await responses. New s60 notes: 53e000 is
     FULLY decoded -- clear-then-re-apply pose compose ending in
     type-3 partner record (F/B to confirm pose semantics;
     /60 vs 53f3d0's *60 direction difference recorded);
     53d950 FULLY decoded -- voxel-int world offset -> slot+0x138
     re-pose + dual apply paths selected by global byte
     0x140cef64f (F/B to name the global + apply pair);
     769710 gate helpers 543f20/541bf0/542640/540e60 unclaimed
     (no SYMBOLS rows; B/F to name with census if wanted);
     7699c0 helpers 34bad0/34c1d0/34c390 unclaimed (D/F own
     character semantics; 8/48 temp-append loops recorded);
     pilot-seat-labels event id 22 named for F (vt 0x140b87a88,
     slot0 frees both str16s -- tooltip slot0 offset question
     s59 stands, pilot is the consistent twin);
     leave-wardrobe request vt named for F (1 visible slot).
     Coordinate sea-floor fix (s13) with G unchanged.
  3. Still open: 49bb80 containers beyond decoded
     reset/clear fragments (B lane); definition+0x58 (B);
     dims clamp (s17-20) and list0 alloc (s24/25) pending
     human review; editor flag byte [[editor+0xe38]]
     writers (B lane, s32). Optional small E-lane follow-ups
     if wanted: decode 543f20/541bf0/542640/540e60 (769710
     callees) if B/F want the creature-sit gate internals;
     decode 34bad0/34c1d0/34c390 (7699c0 callees) if D/F want
     the skin-label sources; census 7632d0 (769710 sole caller)
     if wanted; trace editor+0x1588 ctx writers (needs
     Ghidra field-xref -- B lane better placed, s53 parked).
     Restore PROGRESS-E sessions 1-12 if transcripts surface;
     keep appending (do not overwrite).

## 2026-12-09 17:05 UTC (session 61)

- What I looked at this session: FOCUS.md, ../GOAL.md, PROGRESS-E sessions
  13-60 (live file /root/stormworks-re/PROGRESS-E.md; sessions 1-12 still
  missing; in-dir worker-E/PROGRESS-E.md still absent), SYMBOLS-E (687
  lines pre-session) / TYPES-E tails, CONFLICTS.md / overrides.txt /
  REJECTED.txt (no rows for any s61 address except the known
  0x14008fcf0 E-vs-F conflict, untouched; REJECTED still only the
  SYMBOLS-E.txt:383 stale line long-fixed s29/s59). Cross-checked
  SYMBOLS-A..K + PROGRESS-A..K: 0x140543f20 / 0x140541bf0 /
  0x140542640 / 0x140540e60 / 0x14034bad0 / 0x14034c1d0 /
  0x14034c390 have NO SYMBOLS rows (unclaimed per s60; A mentions
  0x1407632d0 only as B-lane lookup caller, no entry name). Took the
  two session-60 optional E-lane follow-ups: (a) decode the four
  769710 callees 543f20/541bf0/542640/540e60; (b) decode the three
  7699c0 callees 34bad0/34c1d0/34c390; plus (c) census caller
  0x1407632d0 window. Editor+0x1588 ctx writers NOT taken (park
  stands, s53). No Ghidra/REA per FOCUS; objdump + python/pefile
  (full-.text raw rel32 E8/E9 census, qword scan, .pdata fragment
  walk, RIP-lea literal decode, objdump call-window reads, float-bit
  verification of every global cited) only. Binary SHA-256
  re-verified d854d69835917fc538e1a47216679729d26550ac96f94fead69109d8480c86e0.
  New scratch in /root/stormworks-re/worker-E/: e61_scan.py/_out.txt
  (fragments + census + qword), e61_scan2.py/_out.txt (true-E8 +
  literals), e61_543f20.txt, e61_541bf0_full.txt (includes 542640
  tail), e61_540e60_full.txt, e61_34bad0.txt, e61_34c1d0.txt,
  e61_34c390.txt, e61_7632d0_ctx.txt (@0x140764300-520),
  e61_symbols.txt (appended to SYMBOLS-E verbatim after cleanup).
  SYMBOLS-E/TYPES-E session-61 blocks appended (8 new lines -> 696;
  every address containing()==self verified programmatically).

- Concrete findings:

  1. **0x140543f20 DECODED: `clear_vehicle_link_slot_358` (158B in 3
     .pdata fragments, head containing()==self).** 5 E8 callers
     (@0x140545235 in 0x1405451b0, @0x1405457b1 in 0x140545700,
     @0x14076975b in 769710, @0x14077d1b4/@0x14077d3b3 in 0x14077d080),
     0 E9/qword. Body (dump e61_543f20.txt): rdi=[body+0x358];
     null -> ret. vcall *0xa0 on [rdi] @0x140543f4c (rax); ebp=0;
     rax null -> field-zero @0x140543f95; else rdx=[body+0x350]:
     nonnull -> 0x1401a6280(ctx, rdx) @0x140543f68, [body+0x350]=0;
     second *0xa0 vcall @0x140543f7a; [body+0x358]=0, [[rdi]+0x250]=0
     @0x140543f87, byte[[rdi]+0x379]=0 @0x140543f8e. Tail (both):
     [[body+0x210]+0x438]=0 dword @0x140543f9c, byte[[body+0x210]
     +0x43c]=0 @0x140543fa2 -- the id/flag pair 769710 gates on.
     True-E8: 1 site (1a6280). NO matrix code -- pure descriptor
     clear. Twin of 540260/540430 clear-chain.

  2. **0x140541bf0 DECODED: `clear_vehicle_link_slot_460_and_repose`
     (2640B / 9 fragments, head containing()==self).** 5 E8 callers
     (@0x1405451ca in 5451b0, @0x140545334 in 0x140545250,
     @0x140769780 in 769710, @0x14077c462 in 0x14077c200,
     @0x14077d81a in 0x14077d4c0), 0 E9/qword. r13=[body+0x460];
     null / [r13+0x28] null / [[+0x28]+0x718] null -> tail-zero.
     World offset (same shape as 53d950 s60): voxel ints
     [r13+0x18/1c/20] *0.25f [0x140bb403c] - [sub+0x720/724/728]
     @0x140541c4c-da through [sub+0x718] 4x4 double + [+0x98..ac]
     -> stack [rsp+0x38/3c/40]. [r13+0x158]!=0 -> 1a6280(ctx) +
     zero @0x140541dbb-c0. byte[body+0x388]!=0 -> tail @0x140541dc7.
     Global byte 0x140cef64f: ==0 -> full pose (543200 identity
     @0x140541e66; [[r13+0x58]+0x7f8]==4 + [r13+0x1608]!=0 -> link
     doubles +0x18..+0x68 else [0x28->+0x718] via 17a9a0; 1773a0 x2;
     vcalls *0x138 @0x1405423d4 + *0x128 @0x1405423fe; 50c310
     @0x140542534); !=0 -> simplified /60 pose (0.5f [0x140bb413c],
     60.0f [0x140bb4be8] div @0x14054243e-48, x+0.4 double
     [0x140bb4558] if ==4 @0x1405424a9; *0x138 @0x140542511 +
     50c310). Tail @0x140542551: mode=(g==0?0x800:0),
     [r13+0x150]=0, dword[r13+0x1618]=-1, [body+0x460]=0,
     50d890(body,ctx,mode) @0x140542583, 1a7180 x2 on
     [body+0x220]/[body+0x228], zero [[body+0x210]+0x458(double)=0,
     +0x460=0, +0x450=0, byte+0x464=0] @0x1405425fe-1d.
     True-E8: 11 sites/8 callees + 2 indirect vcalls.

  3. **0x140542640 DECODED: `apply_vehicle_link_slot_358` (1043B,
     single .pdata containing()==self; dump tail of
     e61_541bf0_full.txt).** 2 E8 callers (@0x140769841 in 769710:
     rcx=lea [holder]+0x64d0 @0x140769837, rdx=rsi=body,
     r8=[elem+0x90]->+0x18 chain @0x14076982e -- slot+0x6380
     binsearch hit; @0x14077d399 in 0x14077d080: rcx=[r14]+0x64d0,
     rdx=rdi, r8 caller slot), 0 E9/qword. [body+0x358]=link
     @0x1405426ab; 1a7810(ctx,[link+0x268]) @0x1405426bc;
     byte[link+0x379]=1 @0x1405426d6, [link+0x250]=body
     @0x1405426dd (exact inverse of 543f20 clears); [body+0x3f8]=0xa
     @0x1405426fa. Pose from body+0xd08..+0xd44 floats (17 reads
     @0x140542704-7b3) via [body+0x208] matrix rows ([+0x18/+0x14
     /+0x1c] muls + -0.1f [0x140bb4f44] / -0.025f [0x140bb4ecc]
     scales) -> stack vecs + local doubles (constants 0x140bb5630
     /0x140bb60c0). 17a260 @0x14054291e -> 1a6b20(ctx,[link+0x268],
     mat) @0x140542930 -> [body+0x350]=rax @0x140542960; 1a7fd0 x3
     for [body+0x220/228/230] @0x140542979/997/9b5; 1a8370 for
     [body+0x248] @0x1405429d3. Tail: [[body+0x210]+0x438]=
     [[link+0x210]+0x98] @0x1405429e6-ec, byte+0x43c=1
     @0x1405429f2 (exact inverse of 543f20 tail). True-E8: 9
     sites/7 callees.

  4. **0x140540e60 DECODED: `apply_vehicle_link_slot_460` (3460B /
     8 fragments, head containing()==self, bool return).** 2 E8
     callers (@0x140769947 in 769710, test al je skip @0x14076994c;
     @0x14077c180 in 0x14077bd80, test al je @0x14077c187),
     0 E9/qword. Early-out (ret 0): *[link+0x148]!=0 &&
     *[link+0x150]!=body -> zero [[body+0x210]+0x458/460/450/
     byte464] @0x140540ec3-d8. Else reset ([body+0x3cc]=
     [body+0x3c8] etc, global-guarded @0x140540eef-54, free
     [body+0x440] if [body+0x448]!=0). Ring idx in [link+0x28->
     +0x250] ring (div @0x140540f95) -> ebx; [[body+0x210]
     +0x458]=[link+0x18] double, +0x460=[link+0x20], +0x450=
     [linkobj+0x178], +0x454=ebx, byte+0x464=1 @0x140540fc0-de;
     [body+0x460]=link, [link+0x1618]=[[body+0x210]+0x98];
     50d890(body,ctx,4) @0x14054100d; 1a7d10(ctx,[body+0x220],
     1.0f) @0x140541024. If [[link+0x28]+0x718]==0 -> ret 1.
     Else 543200 identity @0x1405410d6; mode [[link+0x58]+0x7f8]:
     ==4 -> [link+0x1608] doubles; ==3 -> PI/2 sinf/cosf;
     else -> [0x28->+0x718] 17a9a0. 1773a0 x5. Translation via
     [body+0x208] rows *0.05f [0x140bb3ec0] -0.06f [0x140bb3ef0]
     +0.07f [0x140bb3f04] (alt +0.08f [0x140bb3f20]) +
     [[link+0x58]+0x830/834/838] @0x1405413f2-451. Two apply waves
     (vcalls *0x138/*0x128 x2 @0x14054176c/79c); second identity
     wave (constants 0x140bb5630/0x140bb60c0, ==4 raw doubles /
     ==3 sin-cos+17a9a0 / else 17a9a0); 1a6140(ctx,[body+0x220],
     &pose) @0x140541b5e -> [link+0x158]=rax @0x140541ba0;
     50d800(body,ctx) @0x140541bad, ret 1. True-E8: 20 sites/11
     callees + 3 indirect vcalls. This is the attach inverse of
     541bf0 clear (same +0x458/460/450/464 fields, same
     identity/vcall chain). Note asymmetry vs slot358: slot460
     clear reposes (541bf0 full matrix), slot358 clear (543f20)
     does not -- recorded, no bug claimed.

  5. **0x14034bad0 DECODED: `build_character_axis_label` (1788B,
     single .pdata containing()==self).** Sole E8 @0x140769a30 in
     7699c0, 0 E9/qword. Gate: len [ctx+idx*16+0x11a8]==0 ->
     empty str16 NUL from 0x140ae18ee @0x14034bb20-56. Else local
     str16 @-0x71; switch idx 0..4 (sub chain @0x14034bb74-93,
     default idx>=5): flag (r9b) selects twin per idx -- flag!=0
     literal only: idx0 "[axis 1]  " (0x140b6b780), idx1 "[axis 2]
     " (0x140b6b7d0), idx2 "[axis 3]  " (0x140b6b810), idx3
     "[axis 4]  " (0x140b6b858), idx>=5 "[axis %d]  " format
     (0x140b6b868 + "%d" 0x140b84bdc via 0923b0 sprintf @0x14034bbf2
     + "]  " 0x140b6b864). flag==0 localized + binding: idx0
     "[$[action_left]]/[$[action_right]] " (0x140b6b758), idx1
     "[$[action_up]]/[$[action_down]] " (0x140b6b790), idx2
     "[$[action_pedal_left]]/[$[action_pedal_right]] "
     (0x140b6b7e0), idx3 "[$[action_throttle_up]]/
     [$[action_throttle_down]] " (0x140b6b820) -- lookup via
     0x1402425b0 (x4 sites: @0x14034bf04/bfd0/c09c/c17e), then
     append ctx slot str16 {[ctx+idx*16+0x11a8] buf, len@+8}
     @0x14034bdcb-e31. True-E8: 65 sites/7 callees.

  6. **0x14034c1d0 DECODED: `build_character_trigger_label`
     (442B, single .pdata containing()==self).** Sole E8
     @0x140769ab6 in 7699c0, 0 E9/qword. Gate [ctx+0x1528]==0 ->
     empty NUL @0x14034c201-34. Else flag (r8b): ==0 ->
     "[$[action_trigger]] " (0x140b6b880) via 2425b0
     @0x14034c285 + append {[ctx+0x1520] buf, len [ctx+0x1528]}
     via 17b9a0 @0x14034c298; !=0 -> "[Trigger] " (0x140b6b870)
     @0x14034c2df + append same (len = [ctx+0x1528] +
     template_len). True-E8: 14 sites/6 callees.

  7. **0x14034c390 DECODED: `build_character_hotkey_or_button_label`
     (1085B, single .pdata containing()==self).** Sole E8
     @0x140769b2f in 7699c0, 0 E9/qword. Slot r15=ctx+idx*16;
     gate [slot+0x1228]==0 -> empty NUL @0x14034c3dc-410. flag
     (r9b)!=0 || idx>=6 -> "[Button %d]  " path ("[Button "
     0x140b6ba08 + "%d" via 0923b0 @0x14034c5ce + "] " 0x140b6b8cc)
     @0x14034c56f; flag==0 && idx<6 -> "[$[action_hotkey_"
     (0x140b6b8b8) + (idx+1) via 17c450 "%u" (0x140b915f8)
     @0x14034c474 + "]] " (0x140b6b898) @0x14034c4b1 via 2425b0
     @0x14034c4dd, append {[slot+0x1220] buf, len [slot+0x1228]}
     via 17b9a0 @0x14034c4f0. Button path appends same slot str
     @0x14034c722-776. True-E8: 40 sites/9 callees. All three
     helpers sole-caller = 7699c0; slots are 16B str16 entries at
     ctx+0x11a8 (axis x8), ctx+0x1220 (button x48), ctx+0x1520
     (trigger x1) -- D/F own keybind semantics.

  8. **0x1407632d0 WINDOW: `vehicle_creature_sit_update_driver`
     (10696B single .pdata containing()==self; sole E8
     @0x1407461fe in 0x1407425a0 giant tick, 0 E9/qword).** Window
     @0x140764300-520 (dump e61_7632d0_ctx.txt): per-r14 resolves
     [r14+0x470]/[r14+0x488]/[r14+0x498] ids via 546e20 on
     [holder]+0x6378 ring + vcalls *0xf0/*0xf8/*0xa0 ->
     [r14+0x478]/[r14+0x480]/[r14+0x490] (or -1 store); binsearch
     [holder]+0x6380 ring for [elem+0x98]==[r14+0x498] (div
     @0x1407643f7, hit -> 0x1407644f3) else [r14+0x498]=-1
     @0x14076441f; THEN 769710(holder=r15, rdx=unchanged caller
     arg, r8=r14) @0x14076442a-430 (mov r8,r14 @0x14076442a,
     mov rcx,r15 @0x14076442d -- rdx NOT set in window, callee
     ignores rdx per s60). After: [r14+0x3c8]==0xa gate
     @0x14076443c (jne skip) -> comiss [body+0x3f4] + global
     0x140cef64f + clamp [r14+0x3f0] to [1,2] @0x140764479-494
     -> [r14+0x3cc]=10, [r14+0x3c8]=9 @0x14076449b-a2 + zero
     [r14+0x43c]/[r14+0x3d4]/free [r14+0x440]. Sole caller of
     769710 confirmed in-window; full 10.7KB body NOT decoded
     (B lane; A's P46 lookup site @0x1407637da noted for B only).
     E claims entry + window only.

- Proposed fixes: none applied (read-only; no patch proposed).
  Perf/bug notes for a human (no change without counts):
  (a) Slot460 attach/clear are matrix-heavy (541bf0 2640B + 540e60
      3460B with 2x sinf/cosf + 5x 1773a0 composes + 2 indirect
      vcall waves each) and run on EVERY 769710 invocation that
      passes its gates (creature-sit placement check, sole caller
      7632d0 giant tick). Slot358 pair is cheap (543f20 158B clear
      with 1 E8; 542640 1043B apply with 3x 1a7fd0). If 7632d0
      ticks per creature per frame, the slot460 path profiles
      hot -- counts unverified (no dynamic data).
  (b) 34bad0/34c390 do ~65/40 string-helper calls per label
      (memcpy/reserve/free churn) with sprintf (%d/%u) per
      non-empty slot; 7699c0 calls them 8+1+48 times per build.
      Allocation-heavy if label builds are per-frame; counts
      unverified, no change proposed.
  Standing proposals unchanged (s13 sea-floor copy, s17-20 dims
  clamp, s24/s25 list0 alloc count 4), all pending human review.

- Exact next steps for the following session:
  1. PARKED (do not re-census, needs Ghidra/dynamic worker):
     host+0x12200 drain, body+0x238 consumer, entry+0x178 reader.
     hf+0xc8 CLOSED (s37/s38). body+0x510/+0x528 lifecycle
     CLOSED (s40). Cell install path CLOSED (s41). Tile
     scatter/create chain CLOSED (s42). Overlap scan 8e2570
     CLOSED (s43+s44). Tile-grid wrappers + payload CLOSED
     (s45). Payload owner + codec tail CLOSED (s46).
     852eb0 remainder + factory table + getter census
     CLOSED (s47). Delegate helpers (66) + builders
     22cf40/22f470 CLOSED (s48). Ctor 21f920 + queue helpers
     + E-band slot0s CLOSED (s49). 852eb0-sender codec set
     + 22d250 + handler 783450 CLOSED (s50). Neighbouring
     slot0s 221250/2212d0 + inventory makers
     22fe80/22ff70/225020 + handler 783690 CLOSED (s51).
     Slot0 221470 + wire5/8/11 census + handler 779630
     CLOSED (s52). Slot0 run + sync_item_slot + makers +
     editor dims trace CLOSED (s53). 779630 callees +
     wire48/51 shapes CLOSED (s54). Paired-find 52b130
     (tags 186/187) CLOSED (s55). Formatter 751d70
     (CORRECTED name) + handler 77d860 (wire 13) +
     c_event_logic_to_game base vt CLOSED (s56). Derived vt
     0x140b7c070 (set_interactable_label, id 47) + helpers
     7690f0/544700 CLOSED (s57). Shared entry 53f3d0 +
     sit/unsit notify family (6 twins) + tooltip payload
     751cf0 / vt 0x140b15750 (id 23) CLOSED (s58). Sit-side
     sibling 769340 + apply-side 53e000 (head) + seat-scan
     driver 769590 + helpers 53d950/540260/540430/544670 +
     ring wrappers 5d3d40..5d4100 + tooltip slot0 794e80
     CLOSED (s59). Apply middle 53e000 (FULL) + disconnect
     middle 53d950 (FULL) + neighbours 769710/7699c0/769f20 +
     pilot-seat-labels vt (id 22) + leave-wardrobe vt
     CLOSED (s60). 769710 callees 543f20/541bf0/542640/540e60
     + 7699c0 callees 34bad0/34c1d0/34c390 + driver window
     7632d0 (head) CLOSED (s61). Do not re-open without new
     evidence.
  2. G/A/B/F handoffs outstanding (s30/s33/s34/s39/s41)
     unchanged -- await responses. New s61 notes: slot358/
     slot460 attach/clear pairs named (slot358 clear is
     matrix-free, slot460 clear reposes -- asymmetry recorded,
     B/F to confirm semantics); skin-label helpers named for
     D/F (axis/button/trigger slots at ctx+0x11a8/+0x1220/
     +0x1520, flag twins literal-vs-localized); driver
     7632d0 entry+window named for B (10.7KB body NOT decoded;
     sole caller 7425a0). Coordinate sea-floor fix (s13) with
     G unchanged.
  3. Still open: 49bb80 containers beyond decoded
     reset/clear fragments (B lane); definition+0x58 (B);
     dims clamp (s17-20) and list0 alloc (s24/25) pending
     human review; editor flag byte [[editor+0xe38]]
     writers (B lane, s32). Optional small E-lane follow-ups
     if wanted: decode 543200/50c310/50d890/50d800 (shared
     pose helpers of 541bf0/540e60) if B/F want them named;
     decode 7632d0 body beyond the @0x140764300 window if B
     wants the creature-sit driver; decode 34bad0 idx>=5
     "[axis %d]" default branch joins if D wants exact join
     points; trace editor+0x1588 ctx writers (needs Ghidra
     field-xref -- B lane better placed, s53 parked).
     Restore PROGRESS-E sessions 1-12 if transcripts surface;
     keep appending (do not overwrite).

## 2026-12-09 17:07 UTC (session 62)

- What I looked at this session: FOCUS.md, ../GOAL.md, PROGRESS-E sessions
  13-61 (live file /root/stormworks-re/PROGRESS-E.md; sessions 1-12 still
  missing; in-dir worker-E/PROGRESS-E.md still absent), SYMBOLS-E (696
  lines pre-session) / TYPES-E tails, REJECTED.txt (only the known stale
  SYMBOLS-E.txt:383 line, long-fixed s29/s59; no rows for any s62
  address). Cross-checked SYMBOLS-A..K: 0x140543200 / 0x14050c310 /
  0x14050d890 / 0x14050d800 have NO SYMBOLS rows (unclaimed per s61;
  grep verified s62). Took session-61 next-step-3 first optional
  follow-up only: decode the four shared pose helpers of
  541bf0/540e60 -- 543200 (identity builder), 50c310 (pose apply),
  50d890 (flags/mass pose), 50d800 (pose clear). Remaining s61
  optionals (7632d0 body, 34bad0 idx>=5 joins, editor+0x1588)
  deliberately NOT taken (park stands). No Ghidra/REA per FOCUS;
  objdump + python/pefile (full-.text raw rel32 E8/E9 census, qword
  scan, .pdata fragment walk, float/double global decode) only.
  Binary SHA-256 re-verified
  d854d69835917fc538e1a47216679729d26550ac96f94fead69109d8480c86e0
  (e62_scan_out.txt). New scratch in /root/stormworks-re/worker-E/:
  e62_scan.py/_out.txt, e62_543200.txt, e62_50c310.txt,
  e62_50d800_d890.txt. SYMBOLS-E/TYPES-E session-62 blocks appended
  (4 new lines -> 701; every address containing()==self verified
  programmatically in e62_scan_out.txt).

- Concrete findings:

  1. **0x140543200 DECODED: `build_vehicle_link_flip_pose` (599B,
     single .pdata containing()==self).** 3 E8 callers
     (@0x14053d075 in 0x14053cc90, @0x1405410d6 in 540e60,
     @0x140541e66 in 541bf0), 0 E9/qword/RIP-lea. r9b =
     [[[rcx]+0x58]+0x40] (def flip byte); axis signs bit0->xmm8,
     bit1->xmm9, bit2->xmm13 (lever: 0->+1.0f, 1->-1.0f via
     `(1-b)*2-1` + cmova -1 @0x140543291-2b0). Locals at
     rbp-0x59/-0x49/-0x39 = doubles def+0x818/0x80c/0x800
     (@0x140543249-298), then raw dwords def+0x808/0x814/0x820
     stored at rbp-0x31/-0x41/-0x51 (@0x1405432bd-de) overwriting
     the high halves of the second/third locals -- i.e. each
     "row" local is really {double, dword} packed. Both rows
     normalized in place via `vec3_normalize_in_place 0x140175690`
     (SYMBOLS-H:50) @0x1405432e5/2ee. Mode gate:
     `[def+0x7f8]==4 && [rcx+0x1608]!=0` (@0x1405432f3/fc) ->
     mulss the sign floats into all 8 locals
     (@0x14054332c-360); else identity copy of locals to outputs
     (@0x140543367-399). Outputs: row1 (r8/rdi) gets cross-product
     shape {[0]=m8*m6-m9*m5, [4]=m7*m4-(m9*m4 reloaded),
     [8]=m7*m5-xmm1(m8*m4)} @0x1405433d9-421 plus the three
     un-multiplied components at +0xc/+0x10/+0x14/+0x18/+0x1c/
     +0x20 (interleaved with xmm6-13 restores -- store order in
     dump is scrambled by register reuse; the six scalar stores
     are the evidentiary part). Row2 (rdx/r14) gets the three
     xmm10/11/12 locals at [0]/[4]/[8] @0x14054342e-443.
     True-E8 in-span: 2 sites (175690 x2). NOTE for B/F: the
     "identity" name from s60/s61 ("543200 identity") is
     imprecise -- it builds a def-flip-signed pose frame, identity
     only on the non-mode-4 branch; name above supersedes in
     SYMBOLS-E s62 (last line wins).

  2. **0x14050c310 DECODED: `apply_vehicle_body_pose_to_physics`
     (1003B in 5 contiguous .pdata fragments, head
     containing()==self).** 4 E8 callers (@0x14050aeff in
     0x14050aae0, @0x14050c2ea in 0x14050c2c0, @0x140542534 in
     541bf0, @0x140543e1d in 0x140543460), 0 E9/qword. Body:
     pose36 (r8) copied into local [-0x60] (24B + 8B @+0x10);
     `transform_finite_validate 0x1401e7ce0` (SYMBOLS-F) @
     0x14050c362 on &local+0x20; if al!=0 stores pose into
     [body+0x68..+0x80] @0x14050c36b-7a. Slot220 ([body+0x220]):
     1a6b20(ctx, slot, &body+8) @0x14050c394 (r8=lea body+8 at
     @0x14050c38d); then if [body+0x320]!=0 frees [body+0x318]
     via 9b6ac0 @0x14050c3a8 and zeroes +0x320; [body+0x324]=0
     @0x14050c3c1; IF global byte 0x140cef64f==0 (cmp sil jne
     skip @0x14050c3ba-c8) -> 1a6d30(ctx, slot220, &body+8)
     @0x14050c3d8. Slot228 ([body+0x228]!=0): 9a1120-init 0x80B
     local @0x14050c417; scale=[body+0x204] float; terms
     xmm0=scale*[mat+0x10] (negated via xorps 0x140bb6380 =
     -0.0f bits 0x80000000, verified) then -0.06f (0x140bb3ef0),
     xmm3=scale*[mat+0x0c]*0.5f (0x140bb413c) folded addpd/subsd
     into local pose @0x14050c440-476; 1a6b20 @0x14050c47b.
     Slot230 ([body+0x230]!=0): same but the second term ADDS
     (+scale*[mat+0x0c]*0.5f) @0x14050c4f5 instead of
     subtracting; 1a6b20 @0x14050c4fe. Ring tail (IF
     byte[body+0x388]!=0 @0x14050c50b): div-modulo head/cap on
     [+0x360] buf ring (0x120 stride, elem+8 ptr @0x14050c55a);
     delta = pose24 doubles [body+0x68/0x70/0x78] -
     elem+0x78/0x80/0x88 @0x14050c566-574; delta.x clamped to
     [-scale*[mat+0x08], +scale*|[mat+0x10]|] (sign via xorps
     -0.0) with minsd/maxsd vs 0.0 @0x14050c582-b3; dist2 @
     0x14050c5be-d4 vs 1e-4 double (0x140bb41a8 = 9.999999747e-05,
     verified f64); IF dist2 > 1e-4 && [body+0x370] count > 0
     @0x14050c5e0-ec: loop i<count: idx=(head+i)%cap (divl
     @0x14050c60f), elem2 0x120B stride, 0x90B copy elem+0x18..
     into local [-0x40] via 9a1120 @0x14050c676, local pose +=
     delta, 1a6b20(ctx, elem2, &local) @0x14050c6b2.
     True-E8 in-span: 10 sites (1e7ce0, 1a6b20 x4, 1a6d30,
     9b6ac0, 9a1120 x3, 95c3a0).

  3. **0x14050d890 DECODED: `apply_vehicle_body_mass_flags_pose`
     (529B, single .pdata containing()==self).** 7 E8 callers
     (@0x14050abd6/@0x14050ade9 in 0x14050aae0, @0x14050d20c in
     0x14050c8f0, @0x140540d72 in 0x140540c20, @0x14054100d in
     540e60 (mode 4), @0x140542583 in 541bf0 (mode 0x800 or 0),
     @0x140543e2b in 0x140543460), 0 E9/qword. Stores
     [body+0x398]=r8d @0x14050d89d; gates [body+0x220]/
     [+0x228]/[+0x230] all !=0 else ret (@0x14050d8ae-cd). Wave1:
     1a7d10 x3 with xmm2=0.0f @0x14050d8d9/eb/fd. Wave2: 1a7250
     x3 with a zeroed 16B temp @rsp+0x20 @0x14050d922/947/96c.
     Mode r8d: if [body+0x468]==0 && [body+0x460]==0
     (@0x14050d974-84) and byte[body+0x388]!=0 -> r8d|=2
     (neg/sbb/and2 @0x14050d98d-92); if global byte
     0x140cef64f==0 (@0x14050d996) -> r8d|=0x800 (bts 0xb
     @0x14050d99f); finally r8d |= stored [body+0x398]
     (@0x14050d9a4). Wave3: 1a70d0 x3 with that r8d
     @0x14050d9b5/cb/e1 (slot228/230 reload [body+0x398] as r8d
     -- same value). Friction tail: testb $4,[body+0x398]
     @0x14050d9e6: !=0 -> slot220 1a7f20 with
     xmm2=[mat+0x2c]*0.05f (0x140bb3ec0), slot228/230 1a7f20
     with xmm2 = f32 0x140bb3cd4 (9.999999939e-09 ~ 1e-8)
     @0x14050da05-31; ==0 -> slot220 with
     [mat+0x2c]*[body+0x204] scale @0x14050da33-3b, slot228/230
     with [mat+0x2c]*scale*0.1f (0x140bb3f50)
     @0x14050da51-91. True-E8 in-span: 12 sites/4 callees
     (1a7d10 x3, 1a7250 x3, 1a70d0 x3, 1a7f20 x3).

  4. **0x14050d800 DECODED: `clear_vehicle_body_mass_pose`
     (129B, single .pdata containing()==self).** 1 E8 caller
     (@0x140541bad in 540e60) + 1 E9 tail-jmp (@0x14050c2ff in
     0x14050c2c0, same rcx/rdx args -- raw census; 0x14050c2c0
     itself is the E8 caller of both 50c310 and the E9 into
     50d800, i.e. a combined apply+clear wrapper for B to name).
     Body: if [body+0x220]!=0 -> 1a7180(ctx, slot220, &zero16)
     @0x14050d835 and 1a7250(ctx, slot220, &zero16)
     @0x14050d85a. Tail: qword-zero [body+0x39c]/
     [body+0x3a4]/[body+0x3ac] (xor eax @0x14050d85f-6f) --
     overlaps the +0x398 flags dword stored by its twin 50d890
     (qword at +0x39c covers +0x39c..+0x3a3; recorded as plain
     zeroing, no flag decode claimed). True-E8 in-span: 2 sites
     (1a7180, 1a7250).

- Proposed fixes: none applied (read-only; no patch proposed).
  Perf/bug notes for a human (no change without counts):
  (a) 50c310's ring tail is O(count) with a 0x90B memcpy +
      1a6b20 per element, gated on byte[body+0x388]!=0 AND
      dist2 > 1e-4 -- if the ring is the vehicle-parts list of a
      large vehicle and 50c310 runs per pose update, this is a
      per-frame O(n) pose broadcast; counts unverified (no
      dynamic data).
  (b) 50d890 runs 12 slot-helper calls (3x 1a7d10 + 3x 1a7250 +
      3x 1a70d0 + 3x 1a7f20) on the slot460 attach/clear paths
      (540e60/541bf0) -- adds to the s61(a) matrix-heavy note; no
      change proposed without call-frequency counts.
  Standing proposals unchanged (s13 sea-floor copy, s17-20 dims
  clamp, s24/s25 list0 alloc count 4), all pending human review.

- Exact next steps for the following session:
  1. PARKED (do not re-census, needs Ghidra/dynamic worker):
     host+0x12200 drain, body+0x238 consumer, entry+0x178 reader.
     hf+0xc8 CLOSED (s37/s38). body+0x510/+0x528 lifecycle
     CLOSED (s40). Cell install path CLOSED (s41). Tile
     scatter/create chain CLOSED (s42). Overlap scan 8e2570
     CLOSED (s43+s44). Tile-grid wrappers + payload CLOSED
     (s45). Payload owner + codec tail CLOSED (s46).
     852eb0 remainder + factory table + getter census
     CLOSED (s47). Delegate helpers (66) + builders
     22cf40/22f470 CLOSED (s48). Ctor 21f920 + queue helpers
     + E-band slot0s CLOSED (s49). 852eb0-sender codec set
     + 22d250 + handler 783450 CLOSED (s50). Neighbouring
     slot0s 221250/2212d0 + inventory makers
     22fe80/22ff70/225020 + handler 783690 CLOSED (s51).
     Slot0 221470 + wire5/8/11 census + handler 779630
     CLOSED (s52). Slot0 run + sync_item_slot + makers +
     editor dims trace CLOSED (s53). 779630 callees +
     wire48/51 shapes CLOSED (s54). Paired-find 52b130
     (tags 186/187) CLOSED (s55). Formatter 751d70
     (CORRECTED name) + handler 77d860 (wire 13) +
     c_event_logic_to_game base vt CLOSED (s56). Derived vt
     0x140b7c070 (set_interactable_label, id 47) + helpers
     7690f0/544700 CLOSED (s57). Shared entry 53f3d0 +
     sit/unsit notify family (6 twins) + tooltip payload
     751cf0 / vt 0x140b15750 (id 23) CLOSED (s58). Sit-side
     sibling 769340 + apply-side 53e000 (head) + seat-scan
     driver 769590 + helpers 53d950/540260/540430/544670 +
     ring wrappers 5d3d40..5d4100 + tooltip slot0 794e80
     CLOSED (s59). Apply middle 53e000 (FULL) + disconnect
     middle 53d950 (FULL) + neighbours 769710/7699c0/769f20 +
     pilot-seat-labels vt (id 22) + leave-wardrobe vt
     CLOSED (s60). 769710 callees 543f20/541bf0/542640/540e60
     + 7699c0 callees 34bad0/34c1d0/34c390 + driver window
     7632d0 (head) CLOSED (s61). Shared pose helpers
     543200/50c310/50d890/50d800 CLOSED (s62). Do not re-open
     without new evidence.
  2. G/A/B/F handoffs outstanding (s30/s33/s34/s39/s41)
     unchanged -- await responses. New s62 notes: 543200 is NOT
     a plain identity builder (def-flip-signed frame; name
     corrected s62 for B/F); 50c310 ring tail (body+0x360 ring,
     byte[body+0x388] gate, 1e-4 dist2 threshold) named for B;
     50d890 mode bits (bit2 branch selector, bit1 via
     byte[body+0x388], 0x800 via global byte 0x140cef64f) and
     friction constants (0.05f / 1e-8f / scale / scale*0.1f)
     recorded for B; 50d800 qword clears at +0x39c/a4/ac overlap
     the +0x398 flags dword (plain zero, semantics open for B);
     wrapper 0x14050c2c0 (calls 50c310 E8 + tail-jmps 50d800 E9)
     unclaimed -- B to name if wanted. Coordinate sea-floor
     fix (s13) with G unchanged.
  3. Still open: 49bb80 containers beyond decoded
     reset/clear fragments (B lane); definition+0x58 (B);
     dims clamp (s17-20) and list0 alloc (s24/25) pending
     human review; editor flag byte [[editor+0xe38]]
     writers (B lane, s32). Optional small E-lane follow-ups
     if wanted: decode 7632d0 body beyond the @0x140764300
     window if B wants the creature-sit driver; decode
     34bad0 idx>=5 "[axis %d]" default branch joins if D
     wants exact join points; trace editor+0x1588 ctx
     writers (needs Ghidra field-xref -- B lane better
     placed, s53 parked). Restore PROGRESS-E sessions 1-12
     if transcripts surface; keep appending (do not overwrite).

## 2026-12-09 17:09 UTC (session 63)

- What I looked at this session: FOCUS.md, ../GOAL.md, PROGRESS-E sessions
  13-62 (live file /root/stormworks-re/PROGRESS-E.md; sessions 1-12 still
  missing; in-dir worker-E/PROGRESS-E.md still absent), SYMBOLS-E (701
  lines pre-session) / TYPES-E tails, REJECTED.txt (only the known stale
  SYMBOLS-E.txt:383 line, long-fixed s29/s59; no rows for any s63
  address). Cross-checked SYMBOLS-A..K: 0x14050c2c0 had NO row (s62
  left it unclaimed for B; grep verified s63); 0x14034bad0 already
  claimed by E s61 (extended here, not re-named). Took the first two
  s62 step-3 optionals only: (a) name wrapper 0x14050c2c0 (calls
  50c310 E8 + tail-jmps 50d800 E9), (b) decode 34bad0 idx>=5
  "[axis %d]" default branch joins. Remaining s62 optionals (7632d0
  body, editor+0x1588) deliberately NOT taken (park stands). No
  Ghidra/REA per FOCUS; objdump + python/pefile (full-.text raw rel32
  E8/E9 census, qword scan, .pdata fragment walk, COL/TD parse) only.
  Binary SHA-256 re-verified
  d854d69835917fc538e1a47216679729d26550ac96f94fead69109d8480c86e0
  (e63_scan_out.txt). New scratch in /root/stormworks-re/worker-E/:
  e63_scan.py/_out.txt, e63_50c2c0_raw.txt, e63_34bad0_mechanism.txt,
  e63_vt.py (superseded), e63_vt2.py. SYMBOLS-E/TYPES-E session-63
  blocks appended (3 symbol lines -> 705; every address
  containing()==self verified programmatically in e63_scan_out.txt).

- Concrete findings:

  1. **0x14050c2c0 RESOLVED: `c_scene_object_creature::apply_pose_and_clear_mass`
     (68B single .pdata containing()==self).** Census: E8=0 E9=0,
     qword x1 @0x140b6daa8 (slot37 / +0x128 of vt 0x140b6d980, COL
     0x140be5270 sig=1 off=0 cd=0, TD ".?AUc_scene_object_creature@@"
     pefile-verified s63) -- i.e. a vtable-only entry, never E8-called;
     s62 "combined apply+clear wrapper" note upgraded to a full name
     here. Body (dump e63_50c2c0_raw.txt): copy pose36 (movups [r8],
     movsd [r8+0x10]) to stack [rsp+0x20] @0x14050c2ca-e4; E8
     0x14050c310 @0x14050c2ea (rcx=rcx, rdx=rdx, r8=&copy); restore
     rbx/rdi, add rsp 0x40, pop rdi; E9 tail-jmp 0x14050d800
     @0x14050c2ff (same rcx/rdx). int3 pad to 0x14050c310. Neighbours
     (s63 pefile walk e63_vt2.py): slot36 (+0x120) 0x1400cee90 micro-fn
     (mov [rcx+0x70],rdx; ret, no .pdata), slot38 (+0x130) 0x1402a7130
     = SYMBOLS-D:264 virtual_304_get_world_position (corroborates the
     vt base), slot39 (+0x138) 0x14050c8b0 (undecoded here; A owns
     class). E claims slot37 entry + body only; A owns
     c_scene_object_creature semantics.

  2. **34bad0 idx>=5 default branch DECODED (joins only; s61 head
     stands).** Switch @0x14034bb74-93: test edi je idx0 @0x14034c0ff;
     sub1 je idx1 @0x14034c01d; sub1 je idx2 @0x14034bf51; cmp eax,1
     je idx3 @0x14034be85; else fallthrough default @0x14034bb99
     (idx>=5; flag twin-test lives in each idx0-3 block, NOT in the
     default head -- default reached with flag either value). Default
     mechanism (dump e63_34bad0_mechanism.txt): four str16 locals
     assembled then committed to main local [-0x71]:
     (1) L1 @-0x61 = "[axis " (0x140b6b868, pefile-verified s63) via
     17ca10 edx=7/copy cap 6 @0x14034bbb1-ce;
     (2) digits: 0923b0(buftmp @-0x9, "%d" 0x140b84bdc (verified),
     idx+1) @0x14034bbfd, strlen loop @0x14034bc10-19, L2 @-0x31 via
     17b550/17ca10/9a1120 @0x14034bbe2/23/3b;
     (3) L3 @-0x41 = [L1+digits] via 17b550/17ca10/9a1120 x2
     @0x14034bc4f/67/79/89;
     (4) tmp @[rsp+0x20] = "]  " (0x140b6b864, verified) via 9a1120
     @0x14034bcc3 (cap 4);
     (5) out16 @-0x51 = [L3+tmp] via 17b550/17ca10/9a1120 x2
     @0x14034bcd5/cf3/d02/d18 (len [-0x49] @0x14034bcea);
     (6) COMMIT: 17ca10(rcx=&[-0x71], edx=len) @0x14034bd26,
     r14=buf[-0x71] @0x14034bd2b, if len!=0 9a1120 from out16 buf
     @0x14034bd40, [-0x69]=len @0x14034bd45.
     JOIN (common tail @0x14034bdcb, shared with idx0-3 blocks):
     free out16/L3/tmp/L2/L1 via 9b6ac0 x6 @0x14034bd58-ff (state
     word [-0x79] bit-clears between frees), then rdi=ctx+idx*16+
     0x11a8 (add $0x11a @0x14034bdcf, shl 4 @0x14034bdd6, add ctx
     @0x14034bdda), out init 17b550 @0x14034bdee, reserve+memcpy
     template @0x14034be1b + ctx slot str16 @0x14034be31, free
     template buf @0x14034be4e, ret rax=r12 @0x14034be5b. Each
     idx0-3 block ends with its own template free then falls into
     the same @0x14034bdcb tail. Naive in-span E8 count 68 vs true
     65: 3 bogus hits are immediate-byte artifacts (@0x14034bb7f
     je-rel, @0x14034bb88 je-rel, @0x14034bc24 mid-instruction),
     consistent with s61 true-65 count. Strings re-verified s63 via
     pefile C-string reads (all 11 literals at documented VAs match
     s61). E claims join points only; D/F own keybind semantics.

- Proposed fixes: none applied (read-only; no patch proposed).
  Perf/bug notes for a human (no change without counts):
  (a) 50c2c0's stack copy of pose36 (24B) before the 50c310 call is
      trivial; no perf claim. The slot37 vdispatch means the
      apply+clear pair runs whenever the creature vtable slot is
      invoked -- call frequency unverified (no dynamic data).
  (b) 34bad0's default branch builds 4 intermediate str16s
      (L1/L2/L3/tmp) + out16 before committing to [-0x71], then
      frees all -- extends the s61(b) allocation-churn note for
      idx>=5 only; no change proposed without counts.
  Standing proposals unchanged (s13 sea-floor copy, s17-20 dims
  clamp, s24/s25 list0 alloc count 4), all pending human review.

- Exact next steps for the following session:
  1. PARKED (do not re-census, needs Ghidra/dynamic worker):
     host+0x12200 drain, body+0x238 consumer, entry+0x178 reader.
     hf+0xc8 CLOSED (s37/s38). body+0x510/+0x528 lifecycle
     CLOSED (s40). Cell install path CLOSED (s41). Tile
     scatter/create chain CLOSED (s42). Overlap scan 8e2570
     CLOSED (s43+s44). Tile-grid wrappers + payload CLOSED
     (s45). Payload owner + codec tail CLOSED (s46).
     852eb0 remainder + factory table + getter census
     CLOSED (s47). Delegate helpers (66) + builders
     22cf40/22f470 CLOSED (s48). Ctor 21f920 + queue helpers
     + E-band slot0s CLOSED (s49). 852eb0-sender codec set
     + 22d250 + handler 783450 CLOSED (s50). Neighbouring
     slot0s 221250/2212d0 + inventory makers
     22fe80/22ff70/225020 + handler 783690 CLOSED (s51).
     Slot0 221470 + wire5/8/11 census + handler 779630
     CLOSED (s52). Slot0 run + sync_item_slot + makers +
     editor dims trace CLOSED (s53). 779630 callees +
     wire48/51 shapes CLOSED (s54). Paired-find 52b130
     (tags 186/187) CLOSED (s55). Formatter 751d70
     (CORRECTED name) + handler 77d860 (wire 13) +
     c_event_logic_to_game base vt CLOSED (s56). Derived vt
     0x140b7c070 (set_interactable_label, id 47) + helpers
     7690f0/544700 CLOSED (s57). Shared entry 53f3d0 +
     sit/unsit notify family (6 twins) + tooltip payload
     751cf0 / vt 0x140b15750 (id 23) CLOSED (s58). Sit-side
     sibling 769340 + apply-side 53e000 (head) + seat-scan
     driver 769590 + helpers 53d950/540260/540430/544670 +
     ring wrappers 5d3d40..5d4100 + tooltip slot0 794e80
     CLOSED (s59). Apply middle 53e000 (FULL) + disconnect
     middle 53d950 (FULL) + neighbours 769710/7699c0/769f20 +
     pilot-seat-labels vt (id 22) + leave-wardrobe vt
     CLOSED (s60). 769710 callees 543f20/541bf0/542640/540e60
     + 7699c0 callees 34bad0/34c1d0/34c390 + driver window
     7632d0 (head) CLOSED (s61). Shared pose helpers
     543200/50c310/50d890/50d800 CLOSED (s62). Wrapper
     50c2c0 (creature vt slot37) + 34bad0 idx>=5 joins
     CLOSED (s63). Do not re-open without new evidence.
  2. G/A/B/F handoffs outstanding (s30/s33/s34/s39/s41)
     unchanged -- await responses. New s63 notes: 50c2c0 named
     c_scene_object_creature::apply_pose_and_clear_mass (slot37,
     vtable-only, 0 E8) -- A owns class semantics; slot39
     0x14050c8b0 + slot36 micro 0x1400cee90 left undecoded for A;
     34bad0 default-branch join points (@0x14034bd26 commit,
     @0x14034bdcb common tail) named for D/F. Coordinate
     sea-floor fix (s13) with G unchanged.
  3. Still open: 49bb80 containers beyond decoded
     reset/clear fragments (B lane); definition+0x58 (B);
     dims clamp (s17-20) and list0 alloc (s24/25) pending
     human review; editor flag byte [[editor+0xe38]]
     writers (B lane, s32). Optional small E-lane follow-ups
     if wanted: decode 7632d0 body beyond the @0x140764300
     window if B wants the creature-sit driver; trace
     editor+0x1588 ctx writers (needs Ghidra field-xref --
     B lane better placed, s53 parked); decode slot39
     0x14050c8b0 if A wants the creature vt neighbour named.
     Restore PROGRESS-E sessions 1-12 if transcripts surface;
     keep appending (do not overwrite).

## 2026-12-09 17:13 UTC (session 64)

- What I looked at this session: FOCUS.md, ../GOAL.md, PROGRESS-E sessions
  13-63 (live file /root/stormworks-re/PROGRESS-E.md; sessions 1-12 still
  missing; in-dir worker-E/PROGRESS-E.md still absent), SYMBOLS-E (705
  lines pre-session) / TYPES-E tails, REJECTED.txt (only the known stale
  SYMBOLS-E.txt:383 line, long-fixed s29/s59; no rows for any s64
  address), CONFLICTS.md at /root/PhysicsWorks/ghidra/CONFLICTS.md (no
  rows for 0x14050c8b0 / 0x1401796e0). Cross-checked SYMBOLS-A..K:
  0x14050c8b0 had NO row (s63 left it undecoded for A; grep verified
  s64); 0x1401796e0 likewise unclaimed. Took session-63 next-step-3
  last optional only: decode slot39 0x14050c8b0 (creature vt neighbour).
  Remaining s62/s63 optionals (7632d0 body beyond window, editor+0x1588)
  deliberately NOT taken (park stands). No Ghidra/REA per FOCUS;
  objdump + python/pefile (full-.text raw rel32 E8/E9 census, qword
  scan, .pdata containing() walk, float/double global decode) only.
  Binary SHA-256 re-verified
  d854d69835917fc538e1a47216679729d26550ac96f94fead69109d8480c86e0
  (sha256sum this session). New scratch in /root/stormworks-re/worker-E/:
  e64_50c8b0.txt, e64_50c700.txt, e64_2a7130.txt, e64_scan.py/_out.txt.
  SYMBOLS-E/TYPES-E session-64 blocks appended (2 symbol lines -> 707;
  every address containing()==self verified programmatically).

- Concrete findings:

  1. **0x14050c8b0 RESOLVED: `c_scene_object_creature::push_converted_pose_to_physics`
     (54B single .pdata 0x14050c8b0..0x14050c8e6 containing()==self).**
     Census (e64_scan.py raw rel32): E8=0 E9=0, qword x1 @0x140b6dab8
     -> slot39 (+0x138) of vt 0x140b6d980, COL 0x140be5270 sig=1 off=0
     cd=0, TD ".?AUc_scene_object_creature@@" (pefile-verified s64:
     TD at COL+12 RVA, name bytes at TD+16). I.e. vtable-only, never
     E8-called -- same dispatch shape as slot37 (s63). Body (dump
     e64_50c8b0.txt): r9=rcx (this), r10=rdx (ctx saved),
     rcx+=8 (out = this+8), rdx=r8 (float pose source) @0x14050c8b4-c1;
     E8 convert @0x14050c8c1 -> helper 0x1401796e0 (finding 2);
     rdx=[r9+0x220], test/je ret @0x14050c8c6-e5 (null slot = silent
     no-op AFTER the convert store -- the convert is unconditional);
     else r8=rcx (&this+8, from the post-inc rcx), rcx=r10 (ctx),
     E9 tail-jmp 0x1401a6b20 @0x14050c8dc (physics pose push, 285B
     containing()==self; 64 E8 + 3 E9 image-wide incl. this E9 --
     B/F canonical name for 1a6b20 not claimed here). int3 pad to
     0x14050c8f0 (next .pdata entry, 2402B spawn-init body, sole E8
     caller @0x140535155 in create_scene_object_creature 0x1405350e0
     per SYMBOLS-A:211 -- NOT decoded here, A owns it).
     Distinctness (all three neighbours verified s64):
     - slot37 0x14050c2c0 (s63): pose36 copy -> 0x14050c310 +
       E9 0x14050d800 clear; NO float->double convert, NO +0x220 gate.
     - slot38 0x1402a7130: getter `movups [rcx+0x68] -> [rdx]`
       (+0x78 movsd), 20B + ret, NO .pdata entry -- not claimed.
     - slot36 0x1400cee90: shared stub (xor al,al; ret per G/H lines),
       NOT the s63 "micro-fn" reading [rcx+0x70] -- s63 wording for
       slot36 is superseded by G/H stub evidence; E takes no action
       (no SYMBOLS row for the stub body itself here).
     - slot39's convert+push therefore sits between slot38's read
       and slot37's apply+clear: semantics = take a float36 pose,
       widen to doubles at this+8, push to the +0x220 physics slot
       if one exists. A owns class meaning; E claims entry + body.

  2. **Convert helper 0x1401796e0 recorded (shared, NOT E-owned).**
     178B single .pdata containing()==self; census: 33 E8 (incl.
     @0x14050c8c1) + 2 E9 tail-jmps @0x1402a7157/@0x1402a7aa4
     (fragment owners unknown -- containing() None for both, verified
     s64), 0 qword. Body (objdump s64): reads float36 at rdx
     (movsd @+0/+0xc/+0x18 @0x1401796e4/f1/f6, dwords @+8/+0x14/+0x20
     spills @0x1401796eb/703/70a), writes 9 doubles to rcx
     (cvtss2sd/cvtps2pd chain, stores @+0/+8/+0x10/+0x20/+0x28/+0x30/
     +0x40/+0x48/+0x50 @0x140179711-790), ret @0x140179791. SYMBOLS-E
     line appended ONLY as slot39 evidence (`float36_to_double36_matrix`,
     vague-but-true); B/F own the canonical name if claimed.
     Neighbour 0x14050c700 (432B containing()==self) checked only to
     exclude it: sole E8 @0x1405e085f in 0x1405ddc50, adds r8-pose
     into this+0x68 doubles + 1a6c40 pushes -- a DIFFERENT add-pose
     entry, not slot39; no name claimed (B lane).

  3. **Globals re-verified s64 (pefile dword decode):** 0x140bb434c =
     0x3f800000 (1.0f), 0x140bb42e8 = 0x3f733333 (0.95f), 0x140bb3f50 =
     0x3dcccccd (0.1f), 0x140bb4790 = 0x40200000 (2.5f), 0x140bb3e80 =
     0x3cf5c28f (0.03f), 0x140bb413c = 0x3f000000 (0.5f), 0x140bb6380 =
     0x80000000 (-0.0f sign mask), 0x140bb3ef0 = 0x3d75c28f (0.06f).
     These belong to the adjacent 0x14050c8f0 spawn-init body (not
     decoded here); recorded so the next session does not re-decode
     them as slot39 constants (slot39 itself uses NO float globals).

- Proposed fixes: none applied (read-only; no patch proposed).
  Perf/bug notes for a human (no change without counts):
  (a) Slot39 converts unconditionally, then gates the push on
      [this+0x220]!=0 -- if the slot is routinely null during early
      creature spawn, the 9-double widen is wasted work per call;
      call frequency unverified (vtable-only dispatch, no dynamic
      data). No change proposed.
  (b) Slot37 (apply+clear) vs slot39 (convert+push) vs slot38 (read)
      give the creature three pose entry points with overlapping
      field use (+0x68 pose vs this+8 widened copy vs +0x220 slot);
      whether callers mixing them can desync the widened copy from
      +0x68 is a runtime question for A -- flagged only.
  Standing proposals unchanged (s13 sea-floor copy, s17-20 dims
  clamp, s24/s25 list0 alloc count 4), all pending human review.

- Exact next steps for the following session:
  1. PARKED (do not re-census, needs Ghidra/dynamic worker):
     host+0x12200 drain, body+0x238 consumer, entry+0x178 reader.
     hf+0xc8 CLOSED (s37/s38). body+0x510/+0x528 lifecycle
     CLOSED (s40). Cell install path CLOSED (s41). Tile
     scatter/create chain CLOSED (s42). Overlap scan 8e2570
     CLOSED (s43+s44). Tile-grid wrappers + payload CLOSED
     (s45). Payload owner + codec tail CLOSED (s46).
     852eb0 remainder + factory table + getter census
     CLOSED (s47). Delegate helpers (66) + builders
     22cf40/22f470 CLOSED (s48). Ctor 21f920 + queue helpers
     + E-band slot0s CLOSED (s49). 852eb0-sender codec set
     + 22d250 + handler 783450 CLOSED (s50). Neighbouring
     slot0s 221250/2212d0 + inventory makers
     22fe80/22ff70/225020 + handler 783690 CLOSED (s51).
     Slot0 221470 + wire5/8/11 census + handler 779630
     CLOSED (s52). Slot0 run + sync_item_slot + makers +
     editor dims trace CLOSED (s53). 779630 callees +
     wire48/51 shapes CLOSED (s54). Paired-find 52b130
     (tags 186/187) CLOSED (s55). Formatter 751d70
     (CORRECTED name) + handler 77d860 (wire 13) +
     c_event_logic_to_game base vt CLOSED (s56). Derived vt
     0x140b7c070 (set_interactable_label, id 47) + helpers
     7690f0/544700 CLOSED (s57). Shared entry 53f3d0 +
     sit/unsit notify family (6 twins) + tooltip payload
     751cf0 / vt 0x140b15750 (id 23) CLOSED (s58). Sit-side
     sibling 769340 + apply-side 53e000 (head) + seat-scan
     driver 769590 + helpers 53d950/540260/540430/544670 +
     ring wrappers 5d3d40..5d4100 + tooltip slot0 794e80
     CLOSED (s59). Apply middle 53e000 (FULL) + disconnect
     middle 53d950 (FULL) + neighbours 769710/7699c0/769f20 +
     pilot-seat-labels vt (id 22) + leave-wardrobe vt
     CLOSED (s60). 769710 callees 543f20/541bf0/542640/540e60
     + 7699c0 callees 34bad0/34c1d0/34c390 + driver window
     7632d0 (head) CLOSED (s61). Shared pose helpers
     543200/50c310/50d890/50d800 CLOSED (s62). Wrapper
     50c2c0 (creature vt slot37) + 34bad0 idx>=5 joins
     CLOSED (s63). Creature vt slot39 50c8b0 (+ convert helper
     note) CLOSED (s64). Do not re-open without new evidence.
  2. G/A/B/F handoffs outstanding (s30/s33/s34/s39/s41)
     unchanged -- await responses. New s64 notes: slot39 named
     c_scene_object_creature::push_converted_pose_to_physics
     (slot39, vtable-only) -- A owns class semantics; convert
     helper 0x1401796e0 + push sink 0x1401a6b20 left with vague
     E evidence lines for B/F to claim canonically; add-pose
     neighbour 0x14050c700 (sole caller @0x1405e085f) unclaimed
     for B. Coordinate sea-floor fix (s13) with G unchanged.
  3. Still open: 49bb80 containers beyond decoded
     reset/clear fragments (B lane); definition+0x58 (B);
     dims clamp (s17-20) and list0 alloc (s24/25) pending
     human review; editor flag byte [[editor+0xe38]]
     writers (B lane, s32). Optional small E-lane follow-ups
     if wanted: decode 7632d0 body beyond the @0x140764300
     window if B wants the creature-sit driver; trace
     editor+0x1588 ctx writers (needs Ghidra field-xref --
     B lane better placed, s53 parked).
     Restore PROGRESS-E sessions 1-12 if transcripts surface;
     keep appending (do not overwrite).

## 2026-12-09 17:20 UTC (session 65)

- What I looked at this session: FOCUS.md, ../GOAL.md, PROGRESS-E sessions
  13-64 (live file /root/stormworks-re/PROGRESS-E.md, 8586 lines; sessions
  1-12 still missing, worker-E/PROGRESS-E.md still absent), SYMBOLS-E/TYPES-E
  tails, REJECTED.txt (only the known stale SYMBOLS-E.txt:383 line, long-fixed;
  no rows for s65 addresses), CONFLICTS.md (no rows for 0x1402cdf10 /
  0x1402ce190 / 0x1402cd680). Cross-checked SYMBOLS-A..K: 0x1402cdf10 and
  0x1402ce190 had NO rows; 0x1402cd680 claimed by J (embedded_struct_a0_apply_blob,
  SYMBOLS-J:122). Took session-16 next step 2 (def subobj 56B group record rest
  fields +0x04..+0x37: readers beyond idx_start/count in 0x1402cea60; check
  0x1402cfcb0 template-load path for writers) -- the 56B record's writer is
  0x1402cd680, not 2cfcb0 (J's template builders write geom78 subobjects, not
  these ring records). Parked items (host+0x12200 drain, body+0x238 consumer,
  entry+0x178 reader) deliberately NOT taken. No Ghidra/REA per FOCUS; objdump +
  python/pefile (.pdata containing() walk, float-global decode, shipped .mesh
  parse vs all 1777 files) only. Binary SHA-256 re-verified
  d854d69835917fc538e1a47216679729d26550ac96f94fead69109d8480c86e0
  (sha256sum this session). New scratch in /root/stormworks-re/worker-E/:
  e65_2cd680_apply_blob.txt, e65_2cea60_full.txt, e65_2cdf10.txt, e65_2ce190.txt,
  e65_2cde20.txt, e65_8d7d30.txt. SYMBOLS-E/TYPES-E session-65 blocks appended
  (4 symbol lines; every address containing()==self verified programmatically;
  2cdf10 size corrected 572->620B from pdata span before append).

- Concrete findings:

  1. **56B group record (+0x04..+0x37) RESOLVED: it is a 6-double AABB box,
     read ONLY by the slot87 path.** Record layout (writer-proven, see
     finding 2): `u16 idx_start@+0, u16 idx_count@+2, double box[6]@+8..+0x37`
     (min.xyz,max.xyz). Reader census (full-body re-verification,
     e65_2cea60_full.txt vs e16 dump):
     - Slot66 `definition_mesh_append_one_pair_to_extract 0x1402cea60` reads
       ONLY +0 (@0x1402ceb15) and +2 (@0x1402ceb0f); zero accesses to
       rec+0x04..0x37 anywhere in the body (grep-verified). The box is DROPPED
       on the render/slot66 path.
     - Slot87 sibling `0x1402cdf10` (620B, .pdata 0x1402cdf10..0x1402ce17c,
       NEW s65) reads +0 -> node+0x108 (@0x1402ce01a), +2 -> node+0x10a
       (@0x1402ce03b), and feeds rec+0x08..0x37 (6 doubles) as the box arg
       (r8=[rec+8] via div-mod @0x1402ce0b6-c6) into
       `aabb_compute_from_box_and_transform 0x140185020` (H name,
       SYMBOLS-H:103; out=&stack qwords, xform=rdx matrix @0x1402ce0c6),
       copying the 6 result doubles to node+0x128..0x150
       (@0x1402ce0cb-105). Node also gets pair-slot tag @+0x10c
       (groups_hdr==def+0x40->0, +0x58->1, +0x70->2 @0x1402ce10c-148),
       bytes @+0x11d/+0x11e/+0x15c, float scale @+0x158, ints
       @+0x110/114/118, byte=1 @+0x11c, word 0x0101 @+0x11f -- extending the
       s61 node-field map. Wrapper `0x1402ce190` (310B, NEW s65) calls
       2cdf10 x3 (def+0x40 forwards caller byte_e8; +0x58/+0x70 zero it;
       scale const 5.0f @0x140bb4960 bytes 0000a040 verified s65).
     So s16's "rest fields" question has different answers per path: slot66
     ignores them; slot87 consumes the box. No other readers found in the
     two bodies (2cea60 full-body + 2cdf10 full-body dumps this session).

  2. **Writer located: `embedded_struct_a0_apply_blob 0x1402cd680` (1723B,
     J name retained; E adds field map + shipped validation).** Stream ctx
     (rbp-0x49): cursor@ctx+8, remaining@ctx+0x10, mode@ctx+0x14 (0=read;
     caller 0x1402cdd40 blob load passes mode 0 -- re-verified s65 dump).
     Parse (mode0/read branches; mode1 write branches mirror at
     @0x1402cda6f-c4 / @0x1402cdb2c-52):
     - Header: skip 4x u8 (magic "mesh") @0x1402cd6d1-e4, skip u16 (version;
       7 in shipped files) @0x1402cd6ed-fd.
     - Loop A (iter<countA u16): read u16 cntB + i32 tag. ONLY iter0 &&
       tag==0x13 is consumed: reserve cntB verts @sub+0x18 (0x1408d48f0),
       copy cntB*28B (remaining-gated) @0x1402cd775-a8, colour-remap tag
       bytes vs sub+0x88 table @0x1402cd7c0-823. Other iterations discard
       cntB/tag (both still stream-consumed).
     - i32 cntC: if != [sub+0x10] free+realloc cntC u16s @sub+0x08
       @0x1402cd83f-8f; copy cntC*2B (gated) @0x1402cd898-b8. If cntC!=0,
       GPU-upload copies via 0x14020ff20/0x1408f74b0 @0x1402cd8cf-9c0
       (temp buffers, freed; no stream consume).
     - u16 cntD; alloc cntD x 128B records via 0x1408d7d30
       @0x1402cd9c0-eb (zeroes dword @+0x38, qwords @+0x30/40/48/50/58/60/68,
       str16-inits @+0x10/+0x20 -- e65_8d7d30.txt). Per elem (rbx=elem+8):
       i32->rec+0, i32->rec+4, u16->rec+8, u16->rec+0x78 @0x1402cda14-6d;
       `0x140188c60`(ctx,rec+0x40) @0x1402cdada (6 f32 -> 6 doubles, stream
       24B; verified helper semantics: cvtss2sd/cvtps2pd chain, stores
       doubles @rdx+0/+8/+0x10/+0x18/+0x20/+0x28 in f0..f5 order);
       `net_stream_exchange_string16 0x1401889c0`(ctx,rec+0x10)
       @0x1402cdae7 + (ctx,rec+0x20) @0x1402cdaf4; 12B f32x3 ->
       rec+0x30/rec+0x38 @0x1402cdb04-58.
     - Install loop: word @rec+0x78 selects ring +0x40/+0x58/+0x70 (0/1/2;
       other -> drop @0x1402cdd06); grow `0x1408e2470` (B ring38/J
       slot_array_resize_56 conflict noted, no position); div-mod slot;
       zero @dest+0x08..0x30; copy ONLY [u16 rec+0, u16 rec+2, 6 doubles
       rec+0x40..0x68] into the 56B ring elem @0x1402cdcc8-d02. I.e. the
       128B section record is truncated on install: str16s, vec30 and the
       selector word do not survive into the ring record.
     - Shipped validation (own parser this session): layout above consumes
       ALL 1777 files under rom/meshes/*.mesh exactly (leftover 0 or a
       trailing u16 0; 0 misfits). Micro meshes: one section, f0=0,
       f4=cntC (48/24/6), box = two corners (-0.125^3 .. +0.125^3 variants),
       str10 empty, str20 "ID2", vec30 (1,1,1). Multi-section samples
       (arctic islands): f0/f4 cumulative idx ranges, str20 "ID<n>".
       No OOB/bounds bug in the readers: every count/copy is
       remaining-gated (@0x1402cd789/893/8a8, per-field edi checks)
       and idx_start+idx_count is bounds-checked against vert count in
       2cea60 (@0x1402ceb34) before use.

  3. **Grow-helper identity (recorded, not claimed):** 0x1408e2470 (247B)
     is B's `ring38_realloc_capacity` (SYMBOLS-B:453) vs J's
     `slot_array_resize_56` (SYMBOLS-J:27) -- standing CONFLICT, E takes no
     position. In 2cd680 all three rings (+0x40/+0x58/+0x70) grow via it
     with caller-supplied cap max(2*cap,0x20) @0x1402cdba3-b3 etc.

- Proposed fixes: none applied (read-only; no patch proposed; no bug found
  in this lane this session).
  Perf/correctness notes for a human (no change without counts):
  (a) Slot66 drops the section box entirely, then re-derives per-vertex
      transforms; slot87 recomputes the same AABB per group via 185020.
      If a component populates both paths, the box work is duplicated --
      profiling target only, no change proposed.
  (b) Writer installs only idx pair + box into ring records; the str16s
      and vec30 read from every .mesh section are discarded at load.
      Shipped str20 is just "ID<n>" -- plausibly debug/DAE residue;
      cannot confirm load-bearing status from static evidence alone.
  Standing proposals unchanged (s13 sea-floor copy, s17-20 dims clamp,
  s24/s25 list0 alloc count 4), all pending human review.

- Exact next steps for the following session:
  1. PARKED (do not re-census, needs Ghidra/dynamic worker):
     host+0x12200 drain, body+0x238 consumer, entry+0x178 reader.
     hf+0xc8 CLOSED (s37/s38). body+0x510/+0x528 lifecycle
     CLOSED (s40). Cell install path CLOSED (s41). Tile
     scatter/create chain CLOSED (s42). Overlap scan 8e2570
     CLOSED (s43+s44). Tile-grid wrappers + payload CLOSED
     (s45). Payload owner + codec tail CLOSED (s46).
     852eb0 remainder + factory table + getter census
     CLOSED (s47). Delegate helpers (66) + builders
     22cf40/22f470 CLOSED (s48). Ctor 21f920 + queue helpers
     + E-band slot0s CLOSED (s49). 852eb0-sender codec set
     + 22d250 + handler 783450 CLOSED (s50). Neighbouring
     slot0s 221250/2212d0 + inventory makers
     22fe80/22ff70/225020 + handler 783690 CLOSED (s51).
     Slot0 221470 + wire5/8/11 census + handler 779630
     CLOSED (s52). Slot0 run + sync_item_slot + makers +
     editor dims trace CLOSED (s53). 779630 callees +
     wire48/51 shapes CLOSED (s54). Paired-find 52b130
     (tags 186/187) CLOSED (s55). Formatter 751d70
     (CORRECTED name) + handler 77d860 (wire 13) +
     c_event_logic_to_game base vt CLOSED (s56). Derived vt
     0x140b7c070 (set_interactable_label, id 47) + helpers
     7690f0/544700 CLOSED (s57). Shared entry 53f3d0 +
     sit/unsit notify family (6 twins) + tooltip payload
     751cf0 / vt 0x140b15750 (id 23) CLOSED (s58). Sit-side
     sibling 769340 + apply-side 53e000 (head) + seat-scan
     driver 769590 + helpers 53d950/540260/540430/544670 +
     ring wrappers 5d3d40..5d4100 + tooltip slot0 794e80
     CLOSED (s59). Apply middle 53e000 (FULL) + disconnect
     middle 53d950 (FULL) + neighbours 769710/7699c0/769f20 +
     pilot-seat-labels vt (id 22) + leave-wardrobe vt
     CLOSED (s60). 769710 callees 543f20/541bf0/542640/540e60
     + 7699c0 callees 34bad0/34c1d0/34c390 + driver window
     7632d0 (head) CLOSED (s61). Shared pose helpers
     543200/50c310/50d890/50d800 CLOSED (s62). Wrapper
     50c2c0 (creature vt slot37) + 34bad0 idx>=5 joins
     CLOSED (s63). Creature vt slot39 50c8b0 (+ convert helper
     note) CLOSED (s64). 56B group record rest fields (+0x04..0x37)
     + writer 2cd680 field map + slot87 reader 2cdf10 CLOSED (s65).
     Do not re-open without new evidence.
  2. G/A/B/F handoffs outstanding (s30/s33/s34/s39/s41)
     unchanged -- await responses. New s65 notes: slot87 pair helper
     2cdf10 + wrapper 2ce190 named for B (node+0x128 box semantics are
     B's phys/extract lane); 2cd680 writer map is J-named already
     (E extension only, last line wins per SYMBOLS-E). Coordinate
     sea-floor fix (s13) with G unchanged.
  3. Still open: 49bb80 containers beyond decoded reset/clear
     fragments (B lane); definition+0x58 (B); dims clamp (s17-20)
     and list0 alloc (s24/25) pending human review; editor flag
     byte [[editor+0xe38]] writers (B lane, s32). Optional small
     E-lane follow-ups if wanted: decode 7632d0 body beyond the
     @0x140764300 window if B wants the creature-sit driver; trace
     editor+0x1588 ctx writers (needs Ghidra field-xref -- B lane
     better placed, s53 parked).
     Restore PROGRESS-E sessions 1-12 if transcripts surface;
     keep appending (do not overwrite).

## 2026-12-09 17:36 UTC (session 66)

- What I looked at this session: FOCUS.md, ../GOAL.md, PROGRESS-E sessions
  13-65 (8762 lines; sessions 1-12 still missing; in-dir
  worker-E/PROGRESS-E.md still absent), SYMBOLS-E (712 lines
  pre-session) / TYPES-E tails, REJECTED.txt (4 lines: B:21, B:174
  unusable names; E:383 0x140790f26 inside 0x140790850 -- already
  corrected s29/s59, verified s66 that both correction lines remain
  the last word for that address; K:92 inside-function). Cross-checked
  SYMBOLS-A..K + PROGRESS-A/B/J: sessions 60-65 drifted off-lane into
  B-lane creature/pose code (769710 callees, 50c310 family, 34bad0
  labels, 7632d0 window) -- refocused this session on E-lane
  voxel/terrain/mesh. Ruled out re-opening: tag34 local applier
  0x1404a36e0 (decoded s29/s31, SYMBOLS-E:397; consumer parked
  s30-s32 needs Ghidra/dynamic -- do not re-census); slot36 +0x38
  caveat (closed s16 XML reader + s17 micro writer, TYPES-E s15/s17
  blocks already state both writers store the same shape field);
  dim clamp (s17-20) and list0 alloc (s24/25) still pending human
  review (no new evidence -- not re-litigated). Took the last
  genuinely open E-lane thread: does anything bounds-check the
  surface `shape` int (+0x38) between the XML reader and the
  `shape*0x70` template-table loads? Parked items (host+0x12200
  drain, body+0x238 consumer, entry+0x178 reader) deliberately NOT
  taken. 7632d0 body beyond window (s61-s65 optional) left for B
  (B-lane driver; A's P46 site @0x1407637da also inside it). No
  Ghidra/REA per FOCUS; objdump + python/pefile (full-.text raw
  rel32 E8/E9 census, .pdata containing() walk, C-string decode,
  shipped-XML shape census over all 759 definition files) only.
  Binary SHA-256 re-verified
  d854d69835917fc538e1a47216679729d26550ac96f94fead69109d8480c86e0
  (e66_scan_out.txt). New scratch in /root/stormworks-re/worker-E/:
  e66_scan.py/_out.txt, e66_940390.txt, e66_2cfcb0_head.txt,
  e66_2d50d0_head.txt, e66_2f9f70.txt, e66_2dd9c0.txt.
  SYMBOLS-E/TYPES-E session-66 blocks appended (4 symbol lines ->
  717; every address containing()==self verified programmatically
  in e66_scan_out.txt).

- Concrete findings:

  1. **XML shape reader stores verbatim -- no range check.**
     `xml_read_int_shape 0x140940390` (566B, J name retained; dump
     e66_940390.txt): mode0 (byte[doc+0x498]==0) finds child "shape"
     (0x140b6316c, pefile-verified s66) via 0x1408da990, parses with
     atoi 0x1409b7964, stores eax->[r9] @0x1409403ec; missing tag ->
     attr-list fallback @0x1409403f4, miss -> store 0 @0x140940474-79.
     Mode1 (byte!=0): guards only `[r9]!=0` @0x14094047e-82, then
     formats %lld (0x140ae2d18 verified) of [r9] and emits/replaces
     the attr. No `cmp $0x43/$0x42`, no clamp anywhere in the body.
     E8 callers image-wide = 2 (raw census e66_scan.py):
     @0x1402f8c75 in `surface130_from_xml 0x1402f8b30` (r9=elem+0x38
     lea @0x1402f8c6b) + @0x140903e96 in `vehicle_definition_load_surfaces
     0x140903ad0` (r9=r15+0x38 @0x140903e87). Sibling readers have the
     identical shape: `0x140940150` (rotation -> +0x10) and
     `0x1409405d0` (trans_type -> +0x3c) heads checked s66 -- only
     cmpb/cmpl-$0 mode tests, no range cmp. Contrast the overlap
     predicate `surface130_shape_is_grid_aligned 0x1402f8cc0` which
     DOES gate (`>0x43 -> false` @0x1402f8cc7) -- but that only
     affects culling, not the loads below.

  2. **Forwarder + both template builders index unchecked.**
     `surface130_build_subobjects_from_position 0x1402f9f70` (335B,
     J name): builds mat9 from [elem+0/+4/+8] *0.25f (0x140bb403c)
     via 0x14017a9a0 @0x1402fa002, copies 9 floats, then
     edx=[elem+0x38] @0x1402fa00f -> `0x1402cfcb0(&elem+0x40, edx,
     r8d=[elem+0x3c] @0x1402fa007, &mat)` @0x1402fa07d; second
     edx=[elem+0x38] @0x1402fa08d -> `0x1402d50d0(&elem+0xb8, ...)`
     @0x1402fa099 (dump e66_2f9f70.txt). No cmp on [elem+0x38] in the
     full body. Callers = 2 postinit tails only: @0x14031eb25 (ring
     def+0x48, flag 0) + @0x14031eb55 (ring def+0x60, flag 1
     @0x14031eb4e) in `vehicle_definition_postinit 0x14031e330`,
     looping [def+0x58]/[def+0x70] counts with (head+i)%cap divl.
     Builders (heads dumped s66): `surface130_subobj40_build_geometry
     0x1402cfcb0` (21536B): edx->r15d @0x1402cfcf1, [sub+0x70]=r15d
     @0x1402cfd2d, rcx=shape*0x70 (imul $0x70,%r15 @0x1402cfd8a),
     movups template from 0x140cf4210+rcx @0x1402cfdb0 -- no cmp
     before the multiply (the cmp $3 @0x1402cfe15 is a later
     generation branch). `surface130_subobj_b8_build_geometry
     0x1402d50d0` (34000B): edx->r13d @0x1402d510c, [sub+0x70]=r13d
     @0x1402d5158, imul $0x70,%r13 @0x1402d5199, movups @0x1402d51bf
     -- likewise unchecked. Table extent: 67 records x 0x70 =
     0x140cf4210..0x140cf5f60 (J `shape_template_table_init
     0x140083ef0` fills all 67; .data BSS -- RVA 0xcf4210 is past
     raw end 0xce5e00 (SizeOfRawData 0x2ce00) inside virtual size
     0x66820, runtime-filled; verified s66 pefile). So shape<0 or shape>66 reads outside the 67-record
     table (negative wraps to huge unsigned offset; >66 walks past
     record 66 into adjacent .data).

  3. **Other builder callers are safe (census complete).**
     0x1402cfcb0 E8 x4 (e66 census): @0x1402fa07d (finding 2, the
     shape path) + @0x1402dda83 in 0x1402dd9c0 (edx=r10d=r8d arg
     forwarded @0x1402dd9e2/@0x1402dda47, r8d=0 @0x1402dda44 --
     caller bounds NOT verified s66, J lane) + @0x14031b2ea in
     `vehicle_definition_load_microprocessor_meshes 0x14031b0e0`
     (edx=1 const lea @0x14031b2e6 -- safe) + @0x14047200d in
     0x140471f90 (edx=ebx loop 0..0x42, `cmp $0x43,%ebx; jb`
     @0x140472018-1b -- safe, and corroborates the 67-record table).
     0x1402d50d0 E8 x3: @0x1402fa099 (finding 2) + @0x1402dda7c
     (same 2dd9c0 arg) + @0x14031b332 (edx=1 const @0x14031b32e --
     safe). 0x1402fa0c0 (matrix builder, 18 callers) is not a shape
     consumer. Shipped-data census s66 (own parser): all 759
     rom/data/definitions/*.xml, shape= distinct {0..41,43..58,
     63..66}, min 0 max 66, none negative/>66 -- shipped content is
     clean; the exposure is crafted/modded definition XML or a
     save/stream carrying a surface shape (exchange path for
     surfaces not traced s66; load_surfaces mode1 @0x140903c6f
     branch exists but its shape source was not decoded).

- Proposed fixes (read-only; not applied):
  (a) **Shape clamp at the reader** (preferred, single choke point):
      in `xml_read_int_shape 0x140940390` mode0 store paths
      (@0x1409403ec primary + @0x140940463 fallback), clamp the
      parsed int to unsigned [0,66] before `mov %eax,(%r15)` --
      e.g. `mov %eax,%ecx; cmp $0x42,%ecx; ja 0x140940479` (reuse the
      existing store-0 block) -- mirroring predicate 0x1402f8cc0's
      >0x43 semantics (note predicate allows 67; table loop in
      0x140471f90 bounds at <0x43 i.e. max index 66, so 66 is the
      table-safe max -- predicate's 67 allowance is itself off by
      one vs the table, flagged for J). Effect: crafted shape=999
      or shape=-1 becomes shape 0 (flat template) instead of an
      out-of-table movups read. Risk: low -- shipped shapes are all
      0..66 (census above); only affects out-of-range input. Needs
      J eyeball (J owns reader + table) before applying.
  (b) Alternative (defence in depth): clamp in
      `surface130_build_subobjects_from_position 0x1402f9f70` before
      both edx loads (@0x1402fa00f/@0x1402fa08d), or in each builder
      head before the imul. More sites; (a) preferred. Do NOT patch
      the builders' generation bodies (21KB/34KB) -- head clamp only.
  Standing proposals unchanged (s13 sea-floor copy, s17-20 dims
  clamp, s24/s25 list0 alloc count 4), all pending human review.

- Exact next steps for the following session:
  1. PARKED (do not re-census, needs Ghidra/dynamic worker):
     host+0x12200 drain, body+0x238 consumer, entry+0x178 reader.
     hf+0xc8 CLOSED (s37/s38). body+0x510/+0x528 lifecycle
     CLOSED (s40). Cell install path CLOSED (s41). Tile
     scatter/create chain CLOSED (s42). Overlap scan 8e2570
     CLOSED (s43+s44). Tile-grid wrappers + payload CLOSED
     (s45). Payload owner + codec tail CLOSED (s46).
     852eb0 remainder + factory table + getter census
     CLOSED (s47). Delegate helpers (66) + builders
     22cf40/22f470 CLOSED (s48). Ctor 21f920 + queue helpers
     + E-band slot0s CLOSED (s49). 852eb0-sender codec set
     + 22d250 + handler 783450 CLOSED (s50). Neighbouring
     slot0s 221250/2212d0 + inventory makers
     22fe80/22ff70/225020 + handler 783690 CLOSED (s51).
     Slot0 221470 + wire5/8/11 census + handler 779630
     CLOSED (s52). Slot0 run + sync_item_slot + makers +
     editor dims trace CLOSED (s53). 779630 callees +
     wire48/51 shapes CLOSED (s54). Paired-find 52b130
     (tags 186/187) CLOSED (s55). Formatter 751d70
     (CORRECTED name) + handler 77d860 (wire 13) +
     c_event_logic_to_game base vt CLOSED (s56). Derived vt
     0x140b7c070 (set_interactable_label, id 47) + helpers
     7690f0/544700 CLOSED (s57). Shared entry 53f3d0 +
     sit/unsit notify family (6 twins) + tooltip payload
     751cf0 / vt 0x140b15750 (id 23) CLOSED (s58). Sit-side
     sibling 769340 + apply-side 53e000 (head) + seat-scan
     driver 769590 + helpers 53d950/540260/540430/544670 +
     ring wrappers 5d3d40..5d4100 + tooltip slot0 794e80
     CLOSED (s59). Apply middle 53e000 (FULL) + disconnect
     middle 53d950 (FULL) + neighbours 769710/7699c0/769f20 +
     pilot-seat-labels vt (id 22) + leave-wardrobe vt
     CLOSED (s60). 769710 callees 543f20/541bf0/542640/540e60
     + 7699c0 callees 34bad0/34c1d0/34c390 + driver window
     7632d0 (head) CLOSED (s61). Shared pose helpers
     543200/50c310/50d890/50d800 CLOSED (s62). Wrapper
     50c2c0 (creature vt slot37) + 34bad0 idx>=5 joins
     CLOSED (s63). Creature vt slot39 50c8b0 (+ convert helper
     note) CLOSED (s64). 56B group record rest fields (+0x04..0x37)
     + writer 2cd680 field map + slot87 reader 2cdf10 CLOSED (s65).
     Surface shape bounds (XML reader -> +0x38 -> template loads,
     no clamp) CLOSED (s66) -- proposed fix pending J/human.
     Do not re-open without new evidence.
  2. G/A/B/F handoffs outstanding (s30/s33/s34/s39/s41)
     unchanged -- await responses. New s66 notes: shape clamp
     proposal (a) to J (reader 0x140940390 is J-owned; predicate
     0x1402f8cc0's >0x43 allowance vs table max 66 flagged);
     2dd9c0 edx=r8d arg bounds unverified (J lane -- if J confirms
     bounded, the shape path via 2f9f70 is the only unbounded one).
     Coordinate sea-floor fix (s13) with G unchanged.
  3. Still open: 49bb80 containers beyond decoded
     reset/clear fragments (B lane); definition+0x58 (B);
     dims clamp (s17-20) and list0 alloc (s24/25) pending
     human review; editor flag byte [[editor+0xe38]]
     writers (B lane, s32). Optional small E-lane follow-ups
     if wanted: decode 7632d0 body beyond the @0x140764300
     window if B wants the creature-sit driver; trace
     editor+0x1588 ctx writers (needs Ghidra field-xref --
     B lane better placed, s53 parked); verify 2dd9c0 caller
     bounds for edx (J lane better placed).
     Restore PROGRESS-E sessions 1-12 if transcripts surface;
     keep appending (do not overwrite).

## 2026-12-09 17:34 UTC (session 67)

- What I looked at this session: FOCUS.md, ../GOAL.md, PROGRESS-E sessions
  13-66 (8955 lines pre-session; sessions 1-12 still missing; in-dir
  worker-E/PROGRESS-E.md still absent), SYMBOLS-E (717 lines
  pre-session) / TYPES-E tails, REJECTED.txt (4 lines unchanged: B:21,
  B:174; E:383 corrected s29/s59; K:92). Took the two small E-lane
  leftovers from session 66's shape-bounds work (deliberately did NOT
  take the parked items host+0x12200 drain / body+0x238 consumer /
  entry+0x178 reader, and did not re-open dims clamp (s17-20) or
  list0 alloc (s24/25), still pending human review):
  (1) are the surface130 sibling fields rotation (+0x10) and
  trans_type (+0x3c, both stored verbatim by their XML int readers)
  also consumed unbounded downstream, like shape (+0x38)? (2) is the
  s66-flagged 0x1402dd9c0 builder caller (edx=r8d arg forwarded to the
  template builders) actually bounded? No Ghidra/REA per FOCUS;
  objdump (full-body dumps of both 21KB/34KB builders + matrix builder
  0x1402fa0c0 + both XML loaders) + python/pefile-style scans
  (full-.text rel32 E8/E9 census, .pdata containing() walk, C-string
  decode, shipped-XML census over all 759 definition files) only.
  Binary SHA-256 re-verified
  d854d69835917fc538e1a47216679729d26550ac96f94fead69109d8480c86e0
  (e67_scan_out.txt). New scratch in /root/stormworks-re/worker-E/:
  e67_scan.py/_out.txt, e67_940150.txt, e67_9405d0.txt,
  e67_2ddc00.txt, e67_2dd9c0_full.txt, e67_2cfcb0_full.txt,
  e67_2d50d0_full.txt, e67_2f8b30.txt, e67_903ad0.txt,
  e67_2fa0c0.txt, e67_326d90.txt, e67_327630.txt.
  SYMBOLS-E/TYPES-E session-67 blocks appended (5 symbol lines ->
  723; every address containing()==self verified programmatically
  in e67_scan_out.txt; TYPES-E gains struct e_surface130_sibling_fields).

- Concrete findings:

  1. **trans_type (+0x3c) is DEAD input to geometry generation.**
     Reader `xml_read_int_trans_type 0x1409405d0` (566B in 3 contiguous
     .pdata fragments 248+247+71B -- head 0x1409405d0..0x1409406c8
     containing()==self, dump e67_9405d0.txt; J name retained) is a
     byte-for-byte twin of the shape reader: mode0 atoi-store
     @0x14094062c (fallback @0x1409406a3, miss-store-0 @0x1409406b4),
     mode1 %lld-emit-if-nonzero, no range cmp. E8 callers = 2 (e67
     census): @0x1402f8c84 in `surface130_from_xml 0x1402f8b30`
     (r9=elem+0x3c) + @0x140903ead in `vehicle_definition_load_surfaces
     0x140903ad0`. The stored value reaches the builders only via
     `surface130_build_subobjects_from_position 0x1402f9f70`
     (r8d=[elem+0x3c] @0x1402fa007 -> edx-analog r8d arg of both
     builders). Full-body proof (e67_2cfcb0_full.txt 5634 insns,
     e67_2d50d0_full.txt 9312 insns): in BOTH builders the r8d arg is
     saved `%r8d->%ebx` at entry (@0x1402cfcf7 / @0x1402d5118) and
     then clobbered -- `mov $0x2,%ebx` @0x1402cfed2 (132 insns later)
     / `mov $0x4,%ebx` @0x1402d52f9 (127 insns later) -- with ZERO
     %ebx reads in between (branch-checked: the only back-edges in
     the gaps are the entry matrix-copy loops @0x1402cfd10/@0x1402d5140
     which never touch %ebx; the far `je` generation entries
     @0x1402d0235 (from @0x1402cfe0f) / @0x1402d6372 (from
     @0x1402d5233) likewise overwrite %ebx before any read -- first
     %ebx mention on those paths is a `mov $k,%ebx` write). So a
     crafted trans_type (negative, huge) is stored, forwarded, and
     discarded; it can neither index nor loop unboundedly in either
     builder. (The other forwarder, 0x1402dd9c0, passes r8d=0 anyway
     @0x1402dda44.) No bounds concern; no fix needed for trans_type.

  2. **rotation (+0x10) reaches only a bounded matrix builder.**
     Reader `xml_read_int_rotation 0x140940150` (same 566B 3-fragment
     template, head 0x140940150..0x140940248 containing()==self, dump
     e67_940150.txt; J name retained): tag "rotation" (0x140b5da60,
     pefile-verified s67), mode0 atoi-store @0x1409401ac, mode1
     %lld-emit; no cmp. E8 callers = 2: @0x1402f8c66 in 0x1402f8b30
     (r9=elem+0x10) + @0x140903e82 in 0x140903ad0. Immediate consumer
     in both loaders (mode0 only, doc byte+0x498==0 gate):
     `surface130_matrix_from_orientation_rotation 0x1402fa0c0` (405B,
     CX=orientation=[elem+0xc], DX=rotation=[elem+0x10], r8=&elem+0x14;
     @0x1402f8c92-9c / @0x140903ebb-c7, NEW s67 -- no prior SYMBOLS
     row binary-wide). Decoded head (e67_2fa0c0.txt): ecx cascade
     (test/sub1 je, sub1 je, sub2 je, sub1 je, cmp1 jne -> identity
     fallback @0x1402fa195) and edx->ebx cascade (sub1 je x2, cmp1 ->
     fallback @0x1402fa1e5); helper calls 0x14017a5f0/0x14017a650
     receive only ecx in {-1,1,2,3}; result is 9 int32 products
     written to [r8+0..0x20] (@0x1402fa214-234). No table index, no
     div, no loop by ecx/edx: any crafted rotation (negative, huge)
     yields a bounded (possibly identity) matrix. E8 census for
     2fa0c0 = 18 image-wide (incl. 392640 microprocessor grid x7,
     392ae0 flip, 326d90 flip-transform, 8701d0/874790/874fc0/875e90
     surface code) -- all feed it bounded orientation codes, but
     boundedness is structural (cascade), not caller-dependent.
     (The flip-path helper 0x140327630 similarly gates its jump
     table with `cmp $0x5,%edx; ja` @0x1403276d8 -- checked s67 head;
     J-named direction_code_select_from_matrix.)

  3. **2dd9c0 caller bounds CLOSED: shape arg is 0..66 there.**
     `geom78_build_temp_and_upload 0x1402dd9c0` (473B, J name; dump
     e67_2dd9c0_full.txt): r8d->r10d @0x1402dd9e2, forced r8d=0
     @0x1402dda44, edx=r10d @0x1402dda47 into builder selected by r9b
     (@0x1402dda72-83). E8 callers image-wide = 3, ALL in
     `shape_library_upload_all_variants 0x1402ddc00` (133B single
     .pdata, dump e67_2ddc00.txt; J name retained): ebx starts 0,
     three calls per iteration with r8d=ebx (@0x1402ddc35/4f/65,
     variant combos (r9b,flag)=(0,0)/(1,0)/(0,1)), then `inc %ebx`
     @0x1402ddc6a, rdi+=0x10, `cmp $0x43,%ebx; jb` @0x1402ddc70-73 --
     so ebx in [0,66] at every call. 2ddc00's own E8 callers = 2
     (@0x1406bcc38 in 0x1406b20c0, @0x14086e469 in editor
     0x14086e2f0). This closes s66's "2dd9c0 edx=r8d arg bounds
     unverified (J lane)": verified bounded here; the XML shape path
     via 0x1402f9f70 (edx=[elem+0x38] unchecked, postinit loops over
     def rings +0x48/+0x60) remains the SOLE unbounded template-table
     entry. Builders 2cfcb0/2d50d0 E8 census re-verified s67
     (2cfcb0 x4, 2d50d0 x3 -- identical to s66; no qword/RIP-lea refs).

  4. **Shipped-data census (s67, own parser, <surface> elements).**
     All 759 rom/data/definitions/*.xml: surface rotation in
     {0:17338, 1:608, 2:523, 3:552, absent:15649} -- no float forms
     (float rotations like "3.141593" exist in the corpus but only on
     non-surface elements, i.e. a different (float) reader, not this
     int reader; atoi would truncate them to 3 anyway). Surface
     trans_type in {0:17980, 1:173, 2:250, absent:16267}. Surface
     shape max 66 (re-confirms s66). Orientation (for context) in
     {0..5}. Net: shipped content exercises none of the crafted-value
     paths above; exposure remains crafted/modded definition XML (or
     a save/stream carrying surface130 records -- exchange path for
     surfaces still not traced; load_surfaces mode1 branch exists).

- Proposed fixes: none new (read-only; no patch proposed; no bug
  found in trans_type/rotation this session -- both are safe by
  construction per findings 1-2). The s66 shape-clamp proposal (a)
  (clamp in xml_read_int_shape 0x140940390 mode0 stores to unsigned
  [0,66]) is STRENGTHENED by finding 3: with 2ddc00 bounded, 2f9f70
  (postinit, [elem+0x38] straight from XML) is the only unbounded
  entry, so a reader-side clamp fully covers the template table.
  No sibling clamp needed for rotation/trans_type (dead/bounded).
  Standing proposals unchanged (s13 sea-floor copy, s17-20 dims
  clamp, s24/s25 list0 alloc count 4; s66 shape clamp), all pending
  human review. J eyeball still requested on s66 (a) (J owns reader
  0x140940390 + table; predicate 0x1402f8cc0's >0x43 allowance vs
  table max 66 flagged s66).

- Exact next steps for the following session:
  1. PARKED (do not re-census, needs Ghidra/dynamic worker):
     host+0x12200 drain, body+0x238 consumer, entry+0x178 reader.
     hf+0xc8 CLOSED (s37/s38). body+0x510/+0x528 lifecycle
     CLOSED (s40). Cell install path CLOSED (s41). Tile
     scatter/create chain CLOSED (s42). Overlap scan 8e2570
     CLOSED (s43+s44). Tile-grid wrappers + payload CLOSED
     (s45). Payload owner + codec tail CLOSED (s46).
     852eb0 remainder + factory table + getter census
     CLOSED (s47). Delegate helpers (66) + builders
     22cf40/22f470 CLOSED (s48). Ctor 21f920 + queue helpers
     + E-band slot0s CLOSED (s49). 852eb0-sender codec set
     + 22d250 + handler 783450 CLOSED (s50). Neighbouring
     slot0s 221250/2212d0 + inventory makers
     22fe80/22ff70/225020 + handler 783690 CLOSED (s51).
     Slot0 221470 + wire5/8/11 census + handler 779630
     CLOSED (s52). Slot0 run + sync_item_slot + makers +
     editor dims trace CLOSED (s53). 779630 callees +
     wire48/51 shapes CLOSED (s54). Paired-find 52b130
     (tags 186/187) CLOSED (s55). Formatter 751d70
     (CORRECTED name) + handler 77d860 (wire 13) +
     c_event_logic_to_game base vt CLOSED (s56). Derived vt
     0x140b7c070 (set_interactable_label, id 47) + helpers
     7690f0/544700 CLOSED (s57). Shared entry 53f3d0 +
     sit/unsit notify family (6 twins) + tooltip payload
     751cf0 / vt 0x140b15750 (id 23) CLOSED (s58). Sit-side
     sibling 769340 + apply-side 53e000 (head) + seat-scan
     driver 769590 + helpers 53d950/540260/540430/544670 +
     ring wrappers 5d3d40..5d4100 + tooltip slot0 794e80
     CLOSED (s59). Apply middle 53e000 (FULL) + disconnect
     middle 53d950 (FULL) + neighbours 769710/7699c0/769f20 +
     pilot-seat-labels vt (id 22) + leave-wardrobe vt
     CLOSED (s60). 769710 callees 543f20/541bf0/542640/540e60
     + 7699c0 callees 34bad0/34c1d0/34c390 + driver window
     7632d0 (head) CLOSED (s61). Shared pose helpers
     543200/50c310/50d890/50d800 CLOSED (s62). Wrapper
     50c2c0 (creature vt slot37) + 34bad0 idx>=5 joins
     CLOSED (s63). Creature vt slot39 50c8b0 (+ convert helper
     note) CLOSED (s64). 56B group record rest fields (+0x04..0x37)
     + writer 2cd680 field map + slot87 reader 2cdf10 CLOSED (s65).
     Surface shape bounds (XML reader -> +0x38 -> template loads,
     no clamp) CLOSED (s66) -- proposed fix pending J/human.
     Surface sibling fields (rotation bounded-matrix consumer;
     trans_type dead in builders; 2dd9c0 caller 0..66 bounded)
     CLOSED (s67). Do not re-open without new evidence.
  2. G/A/B/F/J handoffs outstanding (s30/s33/s34/s39/s41/s66)
     unchanged -- await responses. New s67 notes to J: trans_type
     dead-input proof (builders clobber %ebx before any read -- if
     J's geom78 work assumed trans_type selects geometry, it does
     not; r9b selects the builder in 2dd9c0, r8d=0 forced); shape
     clamp (a) now fully covers the table (2ddc00 bounded s67).
     Coordinate sea-floor fix (s13) with G unchanged.
  3. Still open: 49bb80 containers beyond decoded reset/clear
     fragments (B lane); definition+0x58 (B); dims clamp (s17-20)
     and list0 alloc (s24/25) pending human review; editor flag
     byte [[editor+0xe38]] writers (B lane, s32). Optional small
     E-lane follow-ups if wanted: decode 7632d0 body beyond the
     @0x140764300 window if B wants the creature-sit driver; trace
     editor+0x1588 ctx writers (needs Ghidra field-xref -- B lane
     better placed, s53 parked); trace the surface130 exchange
     (mode1/stream) shape source, if a crafted-save shape vector
     needs closing beyond the XML reader (s66/s67 left this open).
     Restore PROGRESS-E sessions 1-12 if transcripts surface;
     keep appending (do not overwrite).

## 2026-12-09 17:37 UTC (session 68)

- What I looked at this session: FOCUS.md, ../GOAL.md, PROGRESS-E sessions
  13-67 (8955 lines pre-session; sessions 1-12 still missing; in-dir
  worker-E/PROGRESS-E.md still absent), SYMBOLS-E (723 lines pre-session) /
  TYPES-E tails, REJECTED.txt (4 lines unchanged), prior dumps
  e67_903ad0.txt / e67_2f8b30.txt. Took session-67 next step 3's E-lane
  item: "trace the surface130 exchange (mode1/stream) shape source, if a
  crafted-save shape vector needs closing beyond the XML reader (s66/s67
  left this open)". No Ghidra/REA per FOCUS; objdump + python/pefile-style
  scans (full-.text raw rel32 E8/E9 census, .pdata containing() walk,
  C-string decode, qword-reference scan) only. Binary SHA-256 re-verified
  d854d69835917fc538e1a47216679729d26550ac96f94fead69109d8480c86e0
  (e68_scan_out.txt). New scratch in /root/stormworks-re/worker-E/:
  e68_scan.py/_out.txt, e68_2f8930.txt, e68_392640.txt, e68_471f90.txt,
  e68_874.txt, e68_loadcaller.txt. SYMBOLS-E/TYPES-E session-68 blocks
  appended (4 symbol lines -> 728; every address containing()==self
  verified programmatically in e68_scan_out.txt).

- Concrete findings:

  1. **There is no surface130 binary/stream exchange. Mode1 is XML-write
     (struct -> XML), and it never writes [elem+0x38].**
     `vehicle_definition_load_surfaces 0x140903ad0` (1081B; J name
     retained, SYMBOLS-J extant) branches on the XML doc mode byte
     [doc+0x498] (`cmpb @0x140903af7; jne 0x140903c6f`). Mode0 (parse,
     @0x140903b04): finds "surface" children (0x140b64598, pefile-verified
     s68) under the surfaces/buoyancy_surfaces tag node, per child allocs
     0x130 (@0x140903bf2), fills via `surface130_from_xml @0x140903c0d`,
     appends to the T8 ring (inline grow 0x1408e2260 @0x140903c2c).
     Mode1 (serialize, @0x140903c6f): allocates 0x60 temp XML nodes via
     0x1408ed140 (@0x140903c98/ce4/d18), walks the EXISTING in-memory ring
     (ring8 stack arg; count [ring+0x10] loop gates @0x140903d99/@ed7),
     and per elem calls the int readers in their mode1 attr-emit
     direction: position 0x140191910 ("position" 0x140b87550 @0x140903e47),
     orientation 0x1408f3920 ("orientation" 0x140b62778 @0x140903e61),
     rotation 0x140940150 @0x140903e82, shape 0x140940390 @0x140903e96,
     trans_type 0x1409405d0 @0x140903ead. Each mode1 reader READS
     [elem+field] and formats %lld into the temp node (s66/s67 reader
     dumps) -- [elem+0x38] is read, never stored. Matrix builder
     0x1402fa0c0 is mode0-only here (@0x140903eb2-b9). No stream ctx, no
     cursor/remaining, no memcpy of surface records anywhere in the
     function: the "exchange" for surfaces is purely the XML doc
     direction bit, driven by sole caller
     `vehicle_definition_xml_load 0x140318e30` (B/J name; E's older
     CONFLICT line stands separately): two calls @0x140318eac
     (ring=&def+0x48, tag "surfaces" 0x140b645c8 verified) +
     @0x140318ec7 (ring=&def+0x60, tag "buoyancy_surfaces" 0x140b645b0
     verified). J's SYMBOLS-J row corroborates: "Mode byte is
     [doc+0x498]"; element_load 0x140903290 searches for "definition"
     and calls xml_load, or builds the element in serialize mode.

  2. **XML parse is the sole external-data shape writer.**
     `surface130_from_xml 0x1402f8b30` (390B; J name retained): zero-inits
     scalars @+0/+8/+0x14/+0x1c/+0x24/+0x2c/+0x34 (note: +0x38 is NOT
     stored by the init sequence -- it is set solely by the reader),
     then reads position/orientation/rotation/shape/trans_type via the
     int helpers (shape: lea elem+0x38 @0x1402f8c6b -> xml_read_int_shape
     @0x1402f8c75), matrix gated [doc+0x498]==0 @0x1402f8c89-9c. E8
     census (e68, raw rel32, 0 E9/qword/RIP-lea): sole caller
     @0x140903c0d (load_surfaces mode0). So the s66 unbounded atoi path
     is the ONLY route by which external file data reaches +0x38.

  3. **All internal shape writers use immediates 0..8 (or 0).**
     (a) NEW `surface130_init_from_fields 0x1402f8a20` (.pdata
     0x1402f8a20..0x1402f8b30, 273B; dump e68_2f8930.txt): copies pos
     int3, orient->+0xc @0x1402f8a3b, rot->+0x10 @0x1402f8a3f, stack-arg
     shape -> [elem+0x38] @0x1402f8a6c (mov 0x60(%rsp),%eax),
     trans_type=0 @0x1402f8a6f, subobj zero-inits, matrix @0x1402f8b21.
     E8 callers = 22, ALL in `geom78_array_build_all_shapes
     0x140471f90` (@0x14047204c..@0x1404729fa; J name extant), each
     passing the stack shape as an immediate from {1,2,6,7,8}
     (movl $k,0x20(%rsp) verified 22/22, dump e68_471f90.txt) -- a
     bounded subset of the 67-record template table.
     (b) NEW `surface130_construct_defaults 0x1402f8930` (225B): zeroes
     all scalar fields incl +0x10/+0x3c, identity int3 groups, subobj
     zero-inits -- but NEVER stores +0x38 (relies on caller). E8
     callers = 9 (e68 census): microprocessor_grid_build_surface_
     containers 0x140392640 x7 (each followed by immediate shape store
     1 @0x140392709/80f or 0 @0x14039278c + boundary 0s; dump
     e68_392640.txt) + editor placement 0x140874790 @0x140874be8 and
     0x140874fc0 @0x14087511f (dump e68_874.txt: immediate stores
     1 @0x140874c37/75171 (the @0x140875171 store is cmp$1-gated on
     [rdi+0x447c]), 2..8 @0x140874f0b-f83, or cmp$1-gated copies of
     r12d=0 / r13d (=0x20-const lea @0x1408748fd in the branch taken)
     @0x140874edb/ef3 -- every value written is a small immediate,
     never stream/XML data; B/F own editor placement semantics).
     No memcpy-based surface130 copy feeds +0x38 from external data
     (the only bulk copies are the identity-mat subobj inits).

- Proposed fixes: none new (read-only; no patch proposed). The s66
  reader-side clamp proposal (a) (clamp parsed int to unsigned [0,66]
  in xml_read_int_shape 0x140940390 mode0 stores @0x1409403ec +
  @0x140940463, reusing the store-0 block @0x140940479) is now FULLY
  sufficient: with (i) 2ddc00 bounded (s67), (ii) no binary/stream
  surface exchange (this session), and (iii) all internal writers
  immediate-bounded (0..8), the XML atoi path via 2f9f70
  (edx=[elem+0x38] -> template builders, postinit over def rings
  +0x48/+0x60) is the sole unbounded entry to the 67-record table.
  No second choke point needed. Standing proposals unchanged (s13
  sea-floor copy, s17-20 dims clamp, s24/s25 list0 alloc count 4; s66
  shape clamp), all pending human review. J eyeball still requested
  on s66 (a) (J owns reader 0x140940390 + table; predicate
  0x1402f8cc0's >0x43 allowance vs table max 66 flagged s66).

- Exact next steps for the following session:
  1. PARKED (do not re-census, needs Ghidra/dynamic worker):
     host+0x12200 drain, body+0x238 consumer, entry+0x178 reader.
     hf+0xc8 CLOSED (s37/s38). body+0x510/+0x528 lifecycle
     CLOSED (s40). Cell install path CLOSED (s41). Tile
     scatter/create chain CLOSED (s42). Overlap scan 8e2570
     CLOSED (s43+s44). Tile-grid wrappers + payload CLOSED
     (s45). Payload owner + codec tail CLOSED (s46).
     852eb0 remainder + factory table + getter census
     CLOSED (s47). Delegate helpers (66) + builders
     22cf40/22f470 CLOSED (s48). Ctor 21f920 + queue helpers
     + E-band slot0s CLOSED (s49). 852eb0-sender codec set
     + 22d250 + handler 783450 CLOSED (s50). Neighbouring
     slot0s 221250/2212d0 + inventory makers
     22fe80/22ff70/225020 + handler 783690 CLOSED (s51).
     Slot0 221470 + wire5/8/11 census + handler 779630
     CLOSED (s52). Slot0 run + sync_item_slot + makers +
     editor dims trace CLOSED (s53). 779630 callees +
     wire48/51 shapes CLOSED (s54). Paired-find 52b130
     (tags 186/187) CLOSED (s55). Formatter 751d70
     (CORRECTED name) + handler 77d860 (wire 13) +
     c_event_logic_to_game base vt CLOSED (s56). Derived vt
     0x140b7c070 (set_interactable_label, id 47) + helpers
     7690f0/544700 CLOSED (s57). Shared entry 53f3d0 +
     sit/unsit notify family (6 twins) + tooltip payload
     751cf0 / vt 0x140b15750 (id 23) CLOSED (s58). Sit-side
     sibling 769340 + apply-side 53e000 (head) + seat-scan
     driver 769590 + helpers 53d950/540260/540430/544670 +
     ring wrappers 5d3d40..5d4100 + tooltip slot0 794e80
     CLOSED (s59). Apply middle 53e000 (FULL) + disconnect
     middle 53d950 (FULL) + neighbours 769710/7699c0/769f20 +
     pilot-seat-labels vt (id 22) + leave-wardrobe vt
     CLOSED (s60). 769710 callees 543f20/541bf0/542640/540e60
     + 7699c0 callees 34bad0/34c1d0/34c390 + driver window
     7632d0 (head) CLOSED (s61). Shared pose helpers
     543200/50c310/50d890/50d800 CLOSED (s62). Wrapper
     50c2c0 (creature vt slot37) + 34bad0 idx>=5 joins
     CLOSED (s63). Creature vt slot39 50c8b0 (+ convert helper
     note) CLOSED (s64). 56B group record rest fields (+0x04..0x37)
     + writer 2cd680 field map + slot87 reader 2cdf10 CLOSED (s65).
     Surface shape bounds (XML reader -> +0x38 -> template loads,
     no clamp) CLOSED (s66) -- proposed fix pending J/human.
     Surface sibling fields (rotation bounded-matrix consumer;
     trans_type dead in builders; 2dd9c0 caller 0..66 bounded)
     CLOSED (s67). Surface130 exchange/stream shape source
     (mode1 = XML-write only; sole external writer = XML atoi)
     CLOSED (s68). Do not re-open without new evidence.
  2. G/A/B/F/J handoffs outstanding (s30/s33/s34/s39/s41/s66/s67)
     unchanged -- await responses. New s68 note to J: no binary
     surface exchange exists to clamp -- reader clamp (a) fully
     covers the table; J's element_load/xml_load mode-byte model
     corroborated independently here. Coordinate sea-floor fix
     (s13) with G unchanged.
  3. Still open: 49bb80 containers beyond decoded reset/clear
     fragments (B lane); definition+0x58 (B); dims clamp (s17-20)
     and list0 alloc (s24/25) pending human review; editor flag
     byte [[editor+0xe38]] writers (B lane, s32). Optional small
     E-lane follow-ups if wanted: decode 7632d0 body beyond the
     @0x140764300 window if B wants the creature-sit driver; trace
     editor+0x1588 ctx writers (needs Ghidra field-xref -- B lane
     better placed, s53 parked).
     Restore PROGRESS-E sessions 1-12 if transcripts surface;
     keep appending (do not overwrite).

## 2026-12-09 17:52 UTC (session 69)

- What I looked at this session: FOCUS.md, ../GOAL.md, PROGRESS-E sessions
  13-68 (live file /root/stormworks-re/PROGRESS-E.md; sessions 1-12 still
  missing; in-dir worker-E/PROGRESS-E.md still absent), SYMBOLS-E (728
  lines pre-session) / TYPES-E tails, REJECTED.txt (4 lines unchanged:
  B x2, E stale s27 line long-fixed s29/s59, K x1). Cross-checked
  SYMBOLS-A..K: 0x140570380 / 0x140575340 / 0x1405723a0 had NO SYMBOLS
  rows (G mentions 570380 only as a callee of his 571350,
  SYMBOLS-G:135); 0x140571690 already claimed by E (SYMBOLS-E:166) with
  "exact blend tail beyond 0x14057179f not decoded" caveat.
  Took the genuinely open E-lane tile-pipeline leaves left partial by
  early sessions: (a) finish 571690 blend; (b) name its caller-side
  sibling stream-exchange leaf 570380 (called from 570ba0 x2 + 571350 +
  57abf0 + 589730); (c) decode 575340 (573e60 state1 tail, was only
  named in the 573e60 SYMBOLS line, never given its own entry);
  (d) note 5723a0 (holder postinit, called from 577860 + 57afc0, was
  only named inside 577860's line). Parked items (host+0x12200 drain,
  body+0x238 consumer, entry+0x178 reader) deliberately NOT taken.
  No Ghidra/REA per FOCUS; objdump (fresh full dumps) + python/pefile
  (PhysicsWorks/scripts/progress.py parse_pe, full-.text raw rel32
  E8/E9 census, qword scan, .pdata containing() walk, float-global
  decode) only. Binary SHA-256 re-verified
  d854d69835917fc538e1a47216679729d26550ac96f94fead69109d8480c86e0
  (sha256sum this session start).
  New scratch in /root/stormworks-re/worker-E/: e69_scan.py/_out.txt
  (census incl. containing() + globals + qword), e69_571690_full.txt
  (0x140571690-0x1405719f0), e69_570380_575340.txt (0x140570380-0x140575340
  span incl. 570800 ctor tail + 5709a0 height sample -- see finding 5),
  e69_575340.txt (575340 slice), e69_5723a0.txt (5723a0 slice).
  SYMBOLS-E/TYPES-E session-69 blocks appended (4 symbol lines ->
  733 total; every address containing()==self verified in
  e69_scan_out.txt; 571690 line is an EXTENSION closing the s1 caveat,
  name retained).

- Concrete findings:

  1. **0x140571690 blend tail CLOSED: 4-corner value noise, bilinear.**
     837B single .pdata containing()==self. Sole E8 callers = ctor
     0x140570800 x2 (@0x14057095e seed 0x4fad4f8 -> [obj+0x918],
     @0x140570975 seed 0xcd4bbc -> [obj+0x91c]). Cell = grid/32
     signed-div with floor fix (@0x140571735-768, ebx=32). Four corner
     hashes h = fract(|sin((y+seed)*12.9898 + (x+seed)*78.233)|) *
     43758.546875 (sin 0x1409dac20 x4, fract 0x1409d9b34 x4, scale
     global 0x140bb4da4 = 43758.546875 verified s69), corners
     (cy,cx), (cy,cx+1), (cy+1,cx), (cy+1,cx+1) each pre-scaled
     *0.5f (0x140bb413c) into xmm12/9/10/0. Fractions fx = rem_y/32
     (idiv + divss @0x1405718b0/e6), fy = rem_x/16 (idiv + shr
     $1,ebx -> /16.0f @0x14057192b/932/944). Blend
     @0x1405718ab-970: result = lerp(lerp(c00,c01,fx),
     lerp(c10,c11,fx), fy) + c-frac terms, accumulated into stack
     [rsp+0x108] (zeroed once @0x140571727). Loop `cmp $1,%ebx; ja`
     @0x140571979 halves ebx per pass (32->16->8->4->2->1); the
     dump shows no per-pass reset of the accumulator -- passes
     after the first add fraction-weighted corner differences at
     finer scales (recorded as observed instruction sequence,
     fBm interpretation descriptive only, not claimed as exact
     mathematics). Returns accumulator in xmm0/xmm1 (@0x14057195e-994).

  2. **0x140570380 IDENTIFIED: tiledef broadcast-exchange leaf.**
     1005B single .pdata. 5 E8 callers (@0x140570caf/57d5c in
     570ba0, @0x1405713ef in G's 571350 serialize_and_write, 
     @0x14057af2b in 57abf0, @0x14058abc8 in 589730), 0 E9/qword.
     Body: 13 sequential ptr-ring walks ({buckets,cap,off,size}),
     each elem gets `call *0x170` (slot46) with (this=elem,
     ctx, data). Walk order: ring@+0xe8 first (head-check je
     @0x1405703b0, divl per elem @0x1405703c3), then
     +0x10,+0x28,+0x40,+0x58,+0x70,+0x88,+0xa0,+0x108,+0x120,
     +0x138,+0x150,+0x168, +0x1f8 last (@0x140570717-754) --
     i.e. 13 of the 24 tiledef containers; the other 11 are
     exchanged by sibling paths (589730's own loops / 570ba0's
     direct container walks). CORRECTION to SYMBOLS-E:177/:211
     (570ba0 "two 0x140570380 calls filling 0x100000 buffers"):
     the calls are this broadcast; the 0x100000 allocs are stream
     temp buffers in 570ba0 (@0x140570c70: mov $0x100000,%ecx
     before call 9b6adc), the buffer is the stream ctx, not a
     string fill. E claims entry + walk order only; slot46
     identity (exchange) left to J (tiledef owner).

  3. **0x140575340 DECODED: marker-height scan + per-peer queue.**
     829B single .pdata, sole E8 @0x1405752ce in 573e60 state1
     (after 569fd0 instantiate-all @0x1405752be). Walks tiledef
     ring stride 0x38 (divl @0x1405753ae by cap@+0x88); per elem:
     [+0x20]->obj null-skip, [obj+0xe0]->marker null-skip,
     [marker+0x10]==5 gate (@0x1405753df), [marker+8]->sub-ring
     (+0x10 count), byte[marker]==0 gate (@0x140575403). Inner
     double loop picks best elem by [+0x38] float max (comiss
     jbe @0x14057546d; ebp/r14d = (i,j) indices). Threshold
     xmm6 = [elem+0x30]*0.1f (0x140bb3f50 = 0.1f verified s69).
     Mode byte [elem+0x2c]: !=0 requires best[+0x70] > xmm6;
     ==0 requires best[+0x38]-best[+0x70] > xmm6 AND
     [[rsp+0x130]+0x120] > 0. Both paths then fan out over the
     peer ring {[r13]+0x1c0 cap+0x1c8 off+0x1cc size+0x1d0}
     (divl @0x140575524/5df) calling maker 0x14022f9c0
     (peer+0x108+0x18, edx=[sub+0x178], r8d=ebp, r9d=r14d,
     stack vec from elem, flag from settings byte+0x34 via
     0x140296940 -- neg/sbb-derived @0x1405754f3-fd (!=0 path)
     / sete-derived @0x1405755b6-ba (==0 path), float stack
     = -xmm6 (!=0) / xmm6 (==0)). E claims scan+queue shape;
     22f9c0's wire/class is F/G lane (not identified s69).

  4. **0x1405723a0 DECODED: holder height-point copy.**
     671B single .pdata, E8 x2 (@0x14057796a in 577860,
     @0x14057b22d in 57afc0). Per tiledef-ring elem (divl
     @0x1405723f8): settings gate -- [elem+0x1ec]!=0 &&
     (gp040 flags [+0x104] & [elem+0x1ec])!=0 -> skip
     (@0x14057241f-27). Else str16 from [elem+0x200]/[elem+0x20c]
     copied to stack temp, 128B block (16 qwords @0x1405724c0-d6)
     + byte [elem+0x218] + float [elem+0x21c] staged, then popped
     into holder+0xa0 ring elem (stride 0xa0, grow 0x1408e98f0
     max(2cap,0x20) @0x140572520, slot div @0x14057253a): str16
     @+0x08/+0x10len, block @+0x18..., byte @+0x98, float @+0x9c.
     Note this is the holder-side twin of the s65 56B group
     record's 128B section record -- different container (holder
     +0xa0 vs def subobj rings), same 128B staging shape. E
     claims copy shape only; consumer of holder+0xa0 ring is
     B/render lane.

  5. **Bonus (same dump span, recorded not claimed): 0x1405709a0
     height sampler.** 157?B body in e69_570380_575340.txt from
     @0x1405709a0: world->patch-local transform (grid*1000 doubles
     0x140bb4938=1000.0, +500.0 0x140bb48f8, clamp [0,1] via
     comisd @0x140570a1c-49), cell = trunc(f*2) dbl->int via
     0x1409d9728, patch index px*2+py @0x140570a7b -> rbx =
     patch_obj (imul $0x168 @0x140570a96), bilinear sample of the
     patch grid floats at +0x2b0 (gate +0x2b8!=0, 2x2 @indices
     rdx,rdx+1,rdx+3,rdx+4 @0x140570b19-34) blended by fract
     parts (0x1409d9b34 x2 @0x140570ad7/e6) + [patch+0x370]
     double @0x140570b7a. E8 census for 5709a0: 0 in e69_scan
     (not censused -- recorded so next session can census+name
     it; B/render lane owns patch-grid semantics).

- Proposed fixes: none applied (read-only; no patch proposed; no bug
  found in these four leaves this session).
  Perf/correctness notes for a human (no change without counts):
  (a) 571690 does 4x sin + 4x fract per call, called only x2 from
      the 0x930 tile ctor at tile-create time -- negligible;
      recorded so nobody profiles it as a per-frame cost.
  (b) 570380 does a divl per elem per ring (13 rings, up to
      thousands of elems on large tiles) on every tiledef
      exchange; if tile (de)serialization profiles hot this is
      the same div-per-elem shape flagged in s14/s32 -- no
      change proposed without counts.
  (c) 575340's inner best-search is O(sub-ring x inner-ring)
      linear with div per elem; runs once per 573e60 state1
      activation -- negligible at load, flagged only if state1
      re-runs per tick (call-frequency unverified).
  Standing proposals unchanged (s13 sea-floor copy, s17-20 dims
  clamp, s24/s25 list0 alloc count 4, s66 shape clamp), all
  pending human review.

- Exact next steps for the following session:
  1. PARKED (do not re-census, needs Ghidra/dynamic worker):
     host+0x12200 drain, body+0x238 consumer, entry+0x178 reader.
     hf+0xc8 CLOSED (s37/s38). body+0x510/+0x528 lifecycle
     CLOSED (s40). Cell install path CLOSED (s41). Tile
     scatter/create chain CLOSED (s42). Overlap scan 8e2570
     CLOSED (s43+s44). Tile-grid wrappers + payload CLOSED
     (s45). Payload owner + codec tail CLOSED (s46).
     852eb0 remainder + factory table + getter census
     CLOSED (s47). Delegate helpers (66) + builders
     22cf40/22f470 CLOSED (s48). Ctor 21f920 + queue helpers
     + E-band slot0s CLOSED (s49). 852eb0-sender codec set
     + 22d250 + handler 783450 CLOSED (s50). Neighbouring
     slot0s 221250/2212d0 + inventory makers
     22fe80/22ff70/225020 + handler 783690 CLOSED (s51).
     Slot0 221470 + wire5/8/11 census + handler 779630
     CLOSED (s52). Slot0 run + sync_item_slot + makers +
     editor dims trace CLOSED (s53). 779630 callees +
     wire48/51 shapes CLOSED (s54). Paired-find 52b130
     (tags 186/187) CLOSED (s55). Formatter 751d70
     (CORRECTED name) + handler 77d860 (wire 13) +
     c_event_logic_to_game base vt CLOSED (s56). Derived vt
     0x140b7c070 (set_interactable_label, id 47) + helpers
     7690f0/544700 CLOSED (s57). Shared entry 53f3d0 +
     sit/unsit notify family (6 twins) + tooltip payload
     751cf0 / vt 0x140b15750 (id 23) CLOSED (s58). Sit-side
     sibling 769340 + apply-side 53e000 (head) + seat-scan
     driver 769590 + helpers 53d950/540260/540430/544670 +
     ring wrappers 5d3d40..5d4100 + tooltip slot0 794e80
     CLOSED (s59). Apply middle 53e000 (FULL) + disconnect
     middle 53d950 (FULL) + neighbours 769710/7699c0/769f20 +
     pilot-seat-labels vt (id 22) + leave-wardrobe vt
     CLOSED (s60). 769710 callees 543f20/541bf0/542640/540e60
     + 7699c0 callees 34bad0/34c1d0/34c390 + driver window
     7632d0 (head) CLOSED (s61). Shared pose helpers
     543200/50c310/50d890/50d800 CLOSED (s62). Wrapper
     50c2c0 (creature vt slot37) + 34bad0 idx>=5 joins
     CLOSED (s63). Creature vt slot39 50c8b0 (+ convert helper
     note) CLOSED (s64). 56B group record rest fields (+0x04..0x37)
     + writer 2cd680 field map + slot87 reader 2cdf10 CLOSED (s65).
     Surface shape bounds CLOSED (s66) -- fix pending J/human.
     Surface sibling fields CLOSED (s67). Surface130 exchange
     source CLOSED (s68). Tile leaves 571690 (blend FULL) +
     570380 (broadcast exchange, CORRECTION to 570ba0 note) +
     575340 (marker scan/queue) + 5723a0 (holder height points)
     CLOSED (s69). Do not re-open without new evidence.
  2. G/A/B/F/J handoffs outstanding (s30/s33/s34/s39/s41/s66/s67)
     unchanged -- await responses. New s69 notes: 570380 is the
     tiledef broadcast-exchange leaf (slot46 *0x170 identity for
     J; G's 571350 is one of its 5 callers -- G to note);
     575340's queue maker 0x14022f9c0 wire/class unidentified
     (F/G to name); 5709a0 patch-height sampler recorded
     unclaimed in finding 5 (B to census+name if wanted).
     Coordinate sea-floor fix (s13) with G unchanged.
  3. Still open: 49bb80 containers beyond decoded reset/clear
     fragments (B lane); definition+0x58 (B); dims clamp (s17-20)
     and list0 alloc (s24/25) pending human review; editor flag
     byte [[editor+0xe38]] writers (B lane, s32). Optional small
     E-lane follow-ups if wanted: census+name 5709a0 (patch
     height sampler, dump in e69_570380_575340.txt); decode
     7632d0 body beyond the @0x140764300 window if B wants the
     creature-sit driver; trace editor+0x1588 ctx writers
     (needs Ghidra field-xref -- B lane better placed, s53 parked).
     Restore PROGRESS-E sessions 1-12 if transcripts surface;
     keep appending (do not overwrite).

## 2026-12-09 17:42 UTC (session 70)

- What I looked at this session: FOCUS.md, ../GOAL.md, PROGRESS-E sessions
  13-69 (live file /root/stormworks-re/PROGRESS-E.md, 9540 lines pre-session;
  sessions 1-12 still missing; in-dir worker-E/PROGRESS-E.md still absent),
  SYMBOLS-E (733 lines pre-session) / TYPES-E tails, REJECTED.txt (4 lines
  unchanged: B x2, E stale s27 line long-fixed s29/s59, K x1), CONFLICTS.md
  (no rows for 0x1405709a0 / 0x14022f9c0; grep verified). Took session-69
  next step 3's first optional follow-up: census+name 5709a0 (patch height
  sampler, dump in e69_570380_575340.txt). CORRECTION to the s69 framing
  up front: 0x1405709a0 was ALREADY claimed since session 6
  (SYMBOLS-E:163 `large_tile_sample_height_from_patches`, concurred by B at
  SYMBOLS-B:441) -- session 69's "recorded not claimed" + "E8 census: 0 in
  e69_scan" meant only that 5709a0 was absent from s69's census target list,
  not that it is unclaimed or uncalled. This session therefore does the
  census s69 skipped, re-verifies the body framing against the fresh dump,
  and closes the second s69 loose end (575340's queue maker 0x14022f9c0,
  "wire/class unidentified"). Parked items (host+0x12200 drain, body+0x238
  consumer, entry+0x178 reader) deliberately NOT taken. No Ghidra/REA per
  FOCUS; objdump (fresh body + both caller windows + maker full body) +
  python/pefile (PhysicsWorks/scripts/progress.py parse_pe, full-.text raw
  rel32 E8/E9 census, qword scan, .pdata containing() walk, float-global
  decode, MSVC RTTI COL/TD parse) only. Binary SHA-256 re-verified
  d854d69835917fc538e1a47216679729d26550ac96f94fead69109d8480c86e0
  (sha256sum this session start).
  New scratch in /root/stormworks-re/worker-E/: e70_scan.py/_out.txt,
  e70_22f9c0.txt (maker full body), e70_574eec_ctx.txt, e70_5f2fb4_ctx.txt.
  SYMBOLS-E/TYPES-E session-70 blocks appended (1 new function line
  0x14022f9c0 + 1 addendum line 0x1405709a0 -> 735 total; every address
  containing()==self verified programmatically in e70_scan_out.txt).

- Concrete findings:

  1. **0x1405709a0 census CLOSED (corrects s69): exactly 2 E8 callers,
     0 E9, 0 qword refs.** Raw full-.text rel32 scan (e70_scan.py):
     @0x1405f2fb4 in `tile_height_query_dispatch 0x1405f2e80` (355B,
     containing()==self) and @0x140574eec in `0x140573e60` (5333B,
     containing()==self). Both match SYMBOLS-E:163's caller list exactly
     (dispatcher + 573e60) -- the s6 geometry line was right; only the
     s69 "0 callers" census note was wrong. Caller windows re-dumped
     this session:
     - Dispatcher @0x1405f2fa2-bb (e70_5f2fb4_ctx.txt): rcx=[lookup+0x20]
       tested nonzero (`test rcx,rcx; je 0x1405f2fbb` -> 0.0f) @0x1405f2fa6-a9,
       xmm1=[rsi] world_x @0x1405f2fb0, xmm2=[rsi+0x10] world_z @0x1405f2fab,
       call @0x1405f2fb4, jmp join @0x1405f2fbe. Null-lookup path above it
       calls sampler 0x1402c48f0 @0x1405f2f9b (entry+0x88 container) --
       the two height paths remain distinct (patch-sample vs
       heightpoint-sample), no cross-read.
     - 573e60 @0x140574eaf-ec (e70_574eec_ctx.txt): gate is the MSVC rand
       `0x1409b379c` (state*0x343fd+0x269ec3 shr16 & 0x7fff; body
       @0x1409b37a5-be dump-verified s70) with `%200==0` test chain
       (@0x140574eb7-ed2: imul 0x51eb851f / sar 6 / imul $0xc8 / cmp jne
       skip @0x140574ed2) -- i.e. a 1-in-200 probabilistic sample gate,
       then rcx=[r13] (holder large tile) @0x140574ee8, xmm2/xmm1 =
       cvtps2pd([rbp-0x60]/[rbp-0x68]) @0x140574ed8-e4, call
       @0x140574eec; post-gate `comiss sample vs -150.0f
       (0x140bb5448 bits 0xc3160000 verified s70) / jbe skip
       @0x140574ef1-fc`. So the 573e60 caller only *uses* samples
       above -150 (sea-floor floor), consistent with the patch base
       double semantics.
  2. **Body framing re-verified (502B single .pdata, ret @0x140570b95;
     dump e69_570380_575340.txt lines 432-560, re-read s70).** Corrections
     to the s6/s69 wording recorded in the SYMBOLS-E s70 addendum:
     (a) patch base rbx = idx*0x168 + rdi(obj) @0x140570a96, so the gate
     `cmpl $0,0x2b8(%rbx,%rdi)` @0x140570aeb is [patch+0x18] tag==0 ->
     zero grids, and `mov 0x2b0(%rbx,%rdi),%r8` @0x140570b06 is
     [patch+0x10] grid ptr (s69's "grid floats at +0x2b0" is
     obj-relative 0x2a0+0x10 -- same field, do not double-offset);
     (b) grid index rdx = 2*ix + iy + iy (@0x140570b0e-17) with cells
     rdx/+3/+1/+4 read @0x140570b19-34 in that order (s6's
     "base/+1/+3/+4" is the value set, not the read order);
     (c) the two cell fractions come from cvttss2si halves [rbp]=ix /
     [rsi]=iy (@0x140570ab6/cb) fed to smoothstep 0x1409d9b34 (edge
     1.0f @0x140bb434c = 0x3f800000 verified) @0x140570ad7/e6, then
     xmm8 multiplies the (+1)-column delta and xmm4 the row delta
     @0x140570b56-76; (d) base = (float)[patch+0xd0] @0x140570b7a-88.
     Globals re-verified: 0x140bb48f8 = 500.0, 0x140bb4938 = 1000.0,
     0x140bb4640 = 1.0 (all f64). NO read of tiledef+0x27c / state+0xc4
     (re-grepped s70) -- sea_floor never enters the patch sampler.
  3. **575340's queue maker IDENTIFIED: `s2c_purchase_fuel_make_and_push
     0x14022f9c0` (249B, wire 54 / 0x36).** Full body (e70_22f9c0.txt):
     alloc 0x40 @0x14022f9e3, wire imm 0x36 @+8 @0x14022f9f0, vt
     0x140b53948 @0x14022fa01 (COL 0x140bc7f40 sig=1, TD@COL+12
     ".?AUc_server_to_client_event_purchase_fuel_from_vehicle@@"
     pefile-verified s70; slot0 (only qword) = 0x140224030, the s49
     exchange codec). Zeroes @+0x10..+0x38, then edx->@+0x10
     @0x14022fa1c, r8d->@+0x14 @0x14022fa20, r9d->@+0x18 @0x14022fa24,
     f32 [rsp+0x60]->@+0x1c @0x14022fa28-2e, dwords [rsp+0x68]->@+0x20
     @0x14022fa38 / [rsp+0x70]->@+0x24 @0x14022fa3c, 3-qword vec
     [rsp+0x78]-ptr->[+0x28/+0x30/+0x38] @0x14022fa44-5c, ptr-ring push
     (grow 0x1408e2260 max(2cap,0x20) @0x14022fa71-7e, div slot
     @0x14022fa99-a1). Census: exactly 2 E8 (both in 575340:
     @0x140575570 !=0 branch, @0x14057562e ==0 branch), 0 E9/qword.
     This is the SENDER-side twin of factory delegate helper
     0x1408f8c80 (wire54, SYMBOLS-E s48: same alloc/imm/vt, then
     slot0-in-object on receive). Cross-lane note recorded without a
     semantics claim: 575340 passes marker-scan-derived values
     ([r12+0x178] id, best-i ebp, best-j r14d, +/-threshold float,
     [r15+0x28], vec) into a purchase-fuel-shaped event -- whether
     wire-54 semantics are genuinely intended for marker broadcasts,
     or the class is being reused as a generic carrier, is an F/G
     judgement; E claims the construction entry only. No other worker
     claims 0x14022f9c0 (grep SYMBOLS-A..K verified s70).

- Proposed fixes: none applied (read-only; no patch proposed; no bug
  found in 5709a0 or 22f9c0 this session). Perf notes for a human
  (no change without counts):
  (a) 5709a0 is 2x floor-double + 2x trunc + 2x smoothstep per call,
      called from the height dispatcher (11 E8 callers of 5f2e80
      image-wide per SYMBOLS-E:164) -- if height queries are
      per-physics-step on many bodies this is the hot sampler;
      counts unverified (no dynamic data), no change proposed.
  (b) The 573e60 1-in-200 rand gate (@0x140574eaf-ee2) means the
      patch sampler's -150 floor check there samples sparsely by
      design; recorded so nobody "optimizes" the gate away.
  Standing proposals unchanged (s13 sea-floor copy, s17-20 dims
  clamp, s24/s25 list0 alloc count 4, s66 shape clamp), all pending
  human review.

- Exact next steps for the following session:
  1. PARKED (do not re-census, needs Ghidra/dynamic worker):
     host+0x12200 drain, body+0x238 consumer, entry+0x178 reader.
     hf+0xc8 CLOSED (s37/s38). body+0x510/+0x528 lifecycle
     CLOSED (s40). Cell install path CLOSED (s41). Tile
     scatter/create chain CLOSED (s42). Overlap scan 8e2570
     CLOSED (s43+s44). Tile-grid wrappers + payload CLOSED
     (s45). Payload owner + codec tail CLOSED (s46).
     852eb0 remainder + factory table + getter census
     CLOSED (s47). Delegate helpers (66) + builders
     22cf40/22f470 CLOSED (s48). Ctor 21f920 + queue helpers
     + E-band slot0s CLOSED (s49). 852eb0-sender codec set
     + 22d250 + handler 783450 CLOSED (s50). Neighbouring
     slot0s 221250/2212d0 + inventory makers
     22fe80/22ff70/225020 + handler 783690 CLOSED (s51).
     Slot0 221470 + wire5/8/11 census + handler 779630
     CLOSED (s52). Slot0 run + sync_item_slot + makers +
     editor dims trace CLOSED (s53). 779630 callees +
     wire48/51 shapes CLOSED (s54). Paired-find 52b130
     (tags 186/187) CLOSED (s55). Formatter 751d70
     (CORRECTED name) + handler 77d860 (wire 13) +
     c_event_logic_to_game base vt CLOSED (s56). Derived vt
     0x140b7c070 (set_interactable_label, id 47) + helpers
     7690f0/544700 CLOSED (s57). Shared entry 53f3d0 +
     sit/unsit notify family (6 twins) + tooltip payload
     751cf0 / vt 0x140b15750 (id 23) CLOSED (s58). Sit-side
     sibling 769340 + apply-side 53e000 (head) + seat-scan
     driver 769590 + helpers 53d950/540260/540430/544670 +
     ring wrappers 5d3d40..5d4100 + tooltip slot0 794e80
     CLOSED (s59). Apply middle 53e000 (FULL) + disconnect
     middle 53d950 (FULL) + neighbours 769710/7699c0/769f20 +
     pilot-seat-labels vt (id 22) + leave-wardrobe vt
     CLOSED (s60). 769710 callees 543f20/541bf0/542640/540e60
     + 7699c0 callees 34bad0/34c1d0/34c390 + driver window
     7632d0 (head) CLOSED (s61). Shared pose helpers
     543200/50c310/50d890/50d800 CLOSED (s62). Wrapper
     50c2c0 (creature vt slot37) + 34bad0 idx>=5 joins
     CLOSED (s63). Creature vt slot39 50c8b0 (+ convert helper
     note) CLOSED (s64). 56B group record rest fields (+0x04..0x37)
     + writer 2cd680 field map + slot87 reader 2cdf10 CLOSED (s65).
     Surface shape bounds CLOSED (s66) -- fix pending J/human.
     Surface sibling fields CLOSED (s67). Surface130 exchange
     source CLOSED (s68). Tile leaves 571690 (blend FULL) +
     570380 (broadcast exchange, CORRECTION to 570ba0 note) +
     575340 (marker scan/queue) + 5723a0 (holder height points)
     CLOSED (s69). Patch sampler 5709a0 census (2 callers, exact)
     + body framing corrections + 575340 maker 22f9c0 (wire54
     purchase-fuel construction) CLOSED (s70). Do not re-open
     without new evidence.
  2. G/A/B/F/J handoffs outstanding (s30/s33/s34/s39/s41/s66/s67)
     unchanged -- await responses. New s70 notes: 5709a0 census
     corrected (2 callers; s69 "0 in e69_scan" was a target-list
     omission, not a finding); 22f9c0 named for F/G (sender-side
     wire-54 twin of factory helper 8f8c80; 575340 reuses the
     purchase-fuel class for marker broadcasts -- F/G to confirm
     whether that is intended carrier reuse). Coordinate sea-floor
     fix (s13) with G unchanged.
  3. Still open: 49bb80 containers beyond decoded reset/clear
     fragments (B lane); definition+0x58 (B); dims clamp (s17-20)
     and list0 alloc (s24/25) pending human review; editor flag
     byte [[editor+0xe38]] writers (B lane, s32). Optional small
     E-lane follow-ups if wanted: decode 7632d0 body beyond the
     @0x140764300 window if B wants the creature-sit driver; trace
     editor+0x1588 ctx writers (needs Ghidra field-xref -- B lane
     better placed, s53 parked).
     Restore PROGRESS-E sessions 1-12 if transcripts surface;
     keep appending (do not overwrite).

## 2026-12-09 17:44 UTC (session 71)

- What I looked at this session: FOCUS.md, ../GOAL.md, PROGRESS-E sessions
  13-70 (live file /root/stormworks-re/PROGRESS-E.md, 9727 lines pre-session;
  sessions 1-12 still missing; in-dir worker-E/PROGRESS-E.md still absent),
  SYMBOLS-E (735 lines pre-session) / TYPES-E tails, REJECTED.txt (4 lines
  unchanged: B x2, E stale s27 line long-fixed s29/s59, K x1), CONFLICTS.md
  (no row for 0x1407632d0; grep verified). Took session-70 next step 3's
  optional E-lane follow-up: decode 7632d0 body beyond the @0x140764300
  window (s61 named `vehicle_creature_sit_update_driver` with only the
  769710 call window decoded, B lane; A noted its P46 lookup site
  SYMBOLS-A:213). No Ghidra/REA per FOCUS; objdump (fresh full dump
  e71_7632d0_full.txt, 0x1407632d0-0x140765c98, 2417 lines) + python/pefile
  (PhysicsWorks/scripts/progress.py parse_pe, full-.text raw rel32 E8 census
  for 7632d0 + 5 callees, float-global decode, jump-table parse @0x140765c5c)
  only. Binary SHA-256 re-verified
  d854d69835917fc538e1a47216679729d26550ac96f94fead69109d8480c86e0
  (sha256sum this session start).
  SYMBOLS-E/TYPES-E session-71 blocks appended (1 EXTENDED line for
  0x1407632d0, name retained from s61; every address containing()==self
  verified this session).

- Concrete findings (all addresses in e71_7632d0_full.txt):

  1. **Entry/args corrected; 5 phases.** 10696B single .pdata
     containing()==self; sole E8 @0x1407461fe (re-censused s71, matches
     s61). rcx = holder ctx (r15, saved [rsp+0x60]; inner obj = [holder]
     deref'd throughout); rdx/r8 unused in body; r9 = peer ctx (r12,
     saved [-0x30(%rbp)]); stack arg5 [rbp+0x300] = creature body (r14);
     r13 = [body+0x210] creature subobj. Head computes forward row
     [-0x70/-0x68/-0x60(%rbp)] = (-[body+0x58], -[body+0x50], -[body+0x48])
     @0x14076336d-405 (the [body+0x08..0x38] terms are each multiplied by
     xmm2 zeroed @0x140763373 -- recorded as written).

  2. **Phase A nearest-seat scan @0x140763478-0x140763d8c.** Skipped
     entirely when (([holder]+0xbaebc ^ [sub+0x98]) & 0x3f) != 0
     @0x140763427-3a (jne -> 0x140764270). Ring {[holder]+0x6398 buf,
     +0x63a0 cap, +0x63a4 head, +0x63a8 count}; per elem: self/linked skip
     @0x1407634ad-cc; dist2 (doubles body+0x68/70/78 vs elem+0x70/78/80)
     gates 400.0 (0x140bb4c9c) @0x14076351d-28, forward-dot > -5.0
     (0x140bb52d8 f64) @0x14076352a-4b, dist2 < best (init 0x7f7fffff
     @0x140bb4e4c) @0x14076354d-59 -> best [-0x28(%rbp)] + [rsp+0x50].
     Sub-scans gated on global byte 0x140cef64f != 0 @0x14076355d-64:
     - (A) state 5: template+0x48 bit6, xor-mask 0x3ff==0, [body+0x3c8]<=1,
       elem+0x8==1, elem+0x128==1, byte elem+0x3ac==0, 100<dist2<40000 vs
       best [rsp+0x5c] @0x140763580-603 -> [body+0x3cc]=prev, [body+0x3c8]=5,
       zero +0x43c/+0x3d4, free [body+0x440] buf, [body+0x470]=elem+0x98
       @0x140763613-80.
     - (B) state 6: template bits 7/8 (thresholds 100.0 / 10000.0 =
       0x140bb4c18 / 0x140bb4d44), elem+0x8==1, dist2<best [rsp+0x54]
       @0x140763687-6ca -> state 6 @0x1407636df-730 + target
       [body+0x3d8/3e0/3e8] = body pos + (body-elem)*100.0 (0x140bb4870)
       @0x140763737-9a.
     - (C) flags &0x810: gp040+0x4d gate @0x1407637b7-c0; elem+0x8==1 ->
       dil=1; ==0x48 (72) -> lookup [elem+0x580] via 0x14050eda0
       @0x1407637da-e0 (A's P46 site, in context; no bound check in this
       caller) + template-flag tests vs [[body+0x208]+0x48] bits 11/4 may
       clear dil @0x1407637e5-810; then [elem+0x3f4]>0, dil!=0,
       dist2<2500.0 (0x140bb4d04), fwd-dot>0.0 (0x140bb3cc0),
       dist2<best [rsp+0x58] @0x140763813-92 -> identity-matrix build +
       0x14050b530(body, &mat) @0x140763898-fc, 15 floats body+0xcc8..0xd04
       widened to stack doubles, matmul 0x14017a260 @0x140763a5d; target =
       elem pos (or via [elem+0x90] chain + 0x1404e33a0 @0x140763a97 when
       byte[body+0x3f4]!=0 && elem+0x8==1) + byte flip [body+0x3f4]
       @0x140763a62-cd; ray query 0x1401a4010(holder+0x64d0, ...) with
       stack args 0xbf/0x7f @0x140763b18-34; hit chain [+0xc0]->[+0x18]
       null-gates @0x140763b41-5c; hit==elem -> best/pos slots updated
       @0x140763b7b-b6 else saved slots restored @0x140763bb8-d3.
     - (D) state 3: template bit3, [body+0x3c8]!=3, [body+0x388]==0,
       elem+0x90 chain, dist2<100.0 @0x140763c08-9d; type=[elem+0x8]-57,
       >14 skip @0x140763ca3-ac; jump table @0x140765c5c (15 entries parsed
       s71): 57/62/63 -> [elem+0xb8] in {1,4} @0x140763ced-fb, 65 ->
       dword @0x140cf5fe0 + [elem+0xc0]*200 == 1 && [elem+0x424] < 0x78
       @0x140763cc1-eb, 67/71 -> direct @0x140763d01, else skip; pass ->
       gate byte[[elem+0x90]->+0x18 + 0x379]==0 @0x140763d01-15, then
       state 3 + [body+0x488]=elem+0x98, [body+0x490]=0 @0x140763d17-85.

  3. **Phase A2 terrain nearest + broadcast @0x140763dac-0x14076425e.**
     Gate [body+0x3f0]<=0 then gp040 byte+0x4d!=0 @0x140763dac-db3;
     ring {[holder]+0xbb268 buf, +0xbb270 cap, +0xbb274 head, +0xbb278
     count}, stride 0x28, pos doubles @+0/+8/+0x10 vs body pos; accept
     dist2 < elem+0x1c (radius2) && dist2 < best -> xmm11/12/13 pos.
     4-unrolled main loop @0x140763e10-fff (offsets +0..+3 divl by cap)
     + remainder loop @0x140764029-b2 (count<4 falls to single loop
     @0x14076400f-17; count==0 skips). Phase-B store gated global!=0 +
     template flags &0x810 @0x1407640c8-e3 (else -> 0x140764263):
     [-0x80(%rbp)]!=0 -> [body+0x3f0]++ and if [body+0x388]==0:
     [body+0x470]=[best+0x98], [478]=[480]=0 @0x1407640e9-22; xmm11/12/13 ->
     [body+0x3d8/3e0/3e8] @0x140764129-3b; [-0x80]==0 -> if best < FLT_MAX:
     [body+0x3f0]++ (only if <=1) else [body+0x3f0]--, both stamping
     [body+0x470]=-1 @0x140764146-87. Then per-peer broadcast loop over
     [r12+0x1c0 ring]: 0x140230ef0(peer+0x108+0x18, edx=[body+0x218],
     r8d=[body+0x3c8], r9d=[body+0x43c], stack &vec=[body+0x3d8..],
     [body+0x3d4], [body+0x3d0], [body+0x470], [body+0x488]) @0x1407641af-257
     (0x140230ef0 unclaimed, 260B; census E8x3 incl. this site).

  4. **Phase B resolve @0x140764270-503 (s61 window re-verified).**
     [body+0x3c8]==10 -> target vec = [body+0x3d8/3e0/3e8] @0x140764270-89.
     Else rax=[body+0x4a0] best seat: null -> skip; type [rax+0x8]==1 &&
     chain [rax+0x90]->[+0]!=0 -> 0x1404e33a0(&local, chain, r8b=
     byte[chain2+0x468c], r9b=1) @0x1407642b3-c2 -> [body+0xd68/d78];
     else elem pos -> [body+0xd68/d70/d78] @0x1407642e3-311. Id resolves:
     [body+0x470]!=-1 -> 0x140546e20(holder+0x6378, id) -> obj, *0xf0 ->
     [body+0x478], *0xf8 -> [body+0x480] @0x140764313-55 (else -1);
     [body+0x488] likewise *0xa0 -> [body+0x490] @0x140764369-9c;
     [body+0x498] binsearch holder+0x6380 ring @0x1407643a9-41f (hit ->
     [body+0x4a0]=elem @0x1407644fc; miss/empty -> -1). THEN 769710
     @0x140764430 (s61). State-10 exit x2 via [body+0x478]->+0x258 and
     [body+0x480]->+0x210 ([sub+0x3f4]>=0 && global!=0): clamp
     [body+0x3f0] to [1,2], [body+0x3cc]=10, [body+0x3c8]=9, zero/free
     @0x140764435-5ae.

  5. **Phase C state-4 trajectory @0x1407645b2-956.** Gate
     [body+0x3c8]==4, rdi=[body+0x478]!=0. Ring [body+0x440 buf,
     +0x448 cap, +0x44c head, +0x450 count], stride 0x50; types {2,3}
     ([elem+0]-2 <= 1 @0x140764602-0a) with [elem+0x20]!=0 re-projected:
     identity mat + slot0 vcall on [holder+0x4990] (r8d=[elem+0x24])
     @0x140764672-87; al!=0 -> world = mat*local([elem+8/10/18]) ->
     [elem+0x38/40/48] @0x140764691-740. Tail: last elem world vs rdi
     pos dist2 > 0.0625 (0x140bb3ef8) @0x14076477f-b5 falls through to
     append (<= -> exit @0x1407647be-c1); count==0 -> straight to append
     @0x1407645d9-db. Append branches: byte[rdi+0x2410]!=0 (sets
     byte[rdi+0x2411]=1): [rdi+0x2418]==0 -> type-1 elem local=world=rdi
     pos @0x140764980-b9; else slot0 vcall (r8d=[rdi+0x241c]) ->
     0x1408bba30 alloc + 0x14017a3e0 transform @0x140764840-950, type 3,
     [elem+0x20/24]=[rdi+0x710/714]. Byte==0: [rdi+0x710]!=0 -> same
     shape type 2 @0x1407649c1-b36; else byte[rdi+0x709]!=0 &&
     [rdi+0x60c]>=0 -> type 0 @0x140764b41-9d.

  6. **Phase D vitals @0x140764956-0x140765c09** (r13 subobj):
     - O2 timer: eax=[sub+0x418]; [sub+0x3f4]>=0 -> eax++ @0x140764ba2
       else eax>0 -> eax-- @0x140764971-7b; clamp [0, 0x8ca0=36000]
       @0x140764ba4-b5 -> [sub+0x418].
     - State-3 follow event: global!=0, template bit3, [body+0x3c8]==3,
       rax=[body+0x490], byte[rax+0x379]==0, dist2(body,rax) < 1.0
       @0x140764bbc-c44 -> alloc 0x28 @0x140764c69, vt 0x140aff198 @0x140764c83,
       tag qword 6 @+8, [[rax+0x210]+0x98]->@+0x10, [[body+0x210]+0x98]->@+0x14,
       byte @+0x18=1 @0x140764c94-ca2, enqueue 0x140236ed0(&[r12+0x340], ev)
       @0x140764cb0; then [body+0x470]!=-1 && global -> state 4
       @0x140764cb7-d5, else global -> [body+0x470]=-1/[478]=[480]=0/
       [body+0x3f0]=0/state 0 @0x140764ce2-d12; common prev/zero/free
       @0x140764d19-58. (vt @0x140aff198 slot0 = 0x14021e870, single-slot
       shape -- bytes "Teleport" follow slot0; COL TD RVA lands in .data
       BSS, name NOT claimed. Wire tag 6.)
     - Marker chain: dword-ring [holder+0x4cb0/4cb8/4cbc/4cc0] linear
       scan for [elem+4]==[body+0x3b8] @0x140764dfd-e36; gates
       [elem+0x10]==5, [elem+8]!=0, [sub+0x10]>0, byte[elem]==0
       @0x140764e36-52; sub-ring scan [obj+0x147c]==[body+0x3bc]
       @0x140764e79-87; [body+0x3c0] < [obj+0xf90] @0x140764e8e-9c ->
       r15 = f80-ring elem @0x140764e9e-bb. If [sub+0x418]>0 &&
       [body+0x460]!=0 && [[[body+0x460]+0x58]+0x7fc] float > 0 (or
       [sub+0x3f4]>0) @0x140764ebf-f7: [body+0x3fc]=that float
       @0x140764efd, xmm14 = -0.2f (0x140bb4fa4) - 2*float @0x140764f06-16;
       if [sub+0x3f4]==0.0f (ucomiss jp/jne @0x140764f1b-25) && >0
       @0x140764f2b-38: edi=[sub+0x98]; global==0 -> single alloc 0x20
       vt 0x140b64af0 (slot0 = shared {i32,i32,bool} codec per s50;
       SYMBOLS-E:599 records this vt in the s50 shared-codec list --
       class name NOT claimed here), tag 0x38=56 @+8 @0x140764fab,
       @+0x10=edi, byte @+0x18=1, enqueue @0x140764fde;
       global!=0 -> per-peer 0x14022ea60(peer+0x108+0x18, edx=edi, r9b=1,
       xmm2=0) @0x140764f4e-9b (0x14022ea60 unclaimed, 181B, census E8x4).
     - Damage accumulator xmm8 (init 0 @0x140764956): holder ring
       [holder+0xbaef8/...0xbaf08] @0x140765019-c2: per elem rcx=[obj],
       d2 vs body pos, rad=max(1.0,[rcx+4]); rad2>d2 ->
       xmm8=min(xmm8,(1-d2/rad2)*[rcx]*(-20.0)) @0x140765093-ba.
       Terrain: 0x14055ca60(holder+0xbaca0,&bodypos,60.0) @0x1407650ee;
       result in (0.1,0.8) -> xmm8=min(xmm8,(res-0.9)*10.0*(-20.0))
       @0x1407650f3-1f. Marker-box loop @0x140765124-37f: [elem+0x10]==5
       gate; bounds [rsi+0x1f0/1f8/200] +/- 10.0 (0x140bb47b0) box test
       vs body pos (six comisd @0x140765243-87); inside: per sub obj
       [obj+0x718]!=0: point = (int(body+0x108)*1000 + vcall*0x130 vec)
       @0x1407652c3-31a; 0x140493960(obj+0x1218, obj+0x738, [obj+0x718],
       obj+0x720, &point, &out) @0x14076531f-4e -> xmm8=min(xmm8,
       out*(-20.0)) @0x140765353-5e. Final: [body+0x400] += xmm8*64.0
       (0x140bb4bec) @0x14076537f-91.
     - Breath block (template bit9 gate @0x1407653cf-f1; bit9 set ->
       skip to @0x140765597): [sub+0x418]>0 && [sub+0x3f4]>0 &&
       [sub+0x404]>=0 -> [body+0x3fc] -= 10.0 @0x1407653f7-432.
       xmm12 select: [body+0xdc4] > 0.95 (0x140bb42e8) -> -10.0
       (0x140bb541c) @0x140765434-4c; else r15!=0: [holder+0x48c]==0 &&
       [r15+0x64]>[holder+0x490] -> transfer @0x14076545a-e9; ratios via
       0x1402edb70(&[r15+0x30]) x2 @0x1407654f3/513: [r15+0x64]/ret < 0.15
       (0x140bb3fa0) -> -10 @0x140765502-09; 0.1 (0x140bb3f50) <
       [r15+0x4c]/ret -> -10 @0x140765522-2d; else +10.0 @0x140765533-37.
       r15==0: depth=[body+0x70]; >6000 (0x140bb49a8) && <=40000
       (0x140bb4a08): xmm12=(1-pow(0x1409bdfc0, 1-(depth-0)*2.2413793e-05
       (0x140bb3d00)))*-10 @0x140765539-88; depth>40000 -> -10
       @0x140765553-57f; depth<=6000 -> +50.0 (0x140bb4bc8) @0x140765593.
     - [sub+0x414] accumulate via spatial 0x140311f10(&[body+0x68],
       [holder]+0xbaef0, r15) @0x140765597-a8: xmm14=(xmm14+ret)*
       dtime([rsp+0x54])*tickfloat([rsp+0x58]) + [sub+0x414], clamp
       [0,100] @0x1407655ad-d3 (xmm14 base = -0.2f global @0x140764de3
       possibly adjusted @0x140764f06-16); >10 -> [body+0x400] -=
       [sub+0x414]*0.01 (0x140bb3dd8) @0x1407655dc-605.
     - Depth term (bit9==0 path): byte[body+0x3b4]==0 -> out via
       0x1402bdfd0(holder+0x68a0, &bodypos, &[body+0x68], &r13slot)
       @0x140765643-63 else [body+0x3c4]; term = clamp01((out-depth-
       20.0)/50.0)*9.5+0.5 (globals 20.0 @0x140bb4b50, 9.5 @0x140bb4ad0,
       0.5 @0x140bb413c) @0x14076566e-ab -> [body+0x3fc] -= term
       @0x1407656ae-bb.
     - Gasp: thresh xmm7 = 12.0 (0x140bb4aec) or 50.0 (xmm9) if
       [body+0x460]!=0 @0x1407656d3-e5; dist = |body pos - [+0x39c..0x3b0]
       triple| (sqrtss / CRT sqrt 0x1409db3e4 @0x140765747);
       dist>thresh && [body+0x3f8]==0 -> [body+0x3f8]=10, penalty =
       (floor_float(clamp01((dist-thresh)/(30.0-thresh))*10+0.5)
       (0x1409d97d8) *0.1*9.0+1.0)*10.0*60.0 @0x14076573b-7bd ->
       [body+0x3fc] -= penalty @0x1407657c5-d2.
     - Integration: [sub+0x3f4] += [body+0x3fc]*dtime*tick then
       += dtime*[body+0x400]*tick @0x1407657db-811; [sub+0x404] =
       clamp(xmm12*dtime*tick + [sub+0x404], 0, 100) @0x140765823-db;
       [sub+0x400] decay *0.95 (0x140bb42e8) when xmm6>0 @0x140765836-79
       (zeroed below 0.01); [sub+0x418] when >301:
       max(301, old + floor_float(xmm7*100.0)) @0x14076587f-af;
       clamps [sub+0x3f4] <= [sub+0x3f8], [sub+0x404] in [0,100]
       @0x1407658b6-db; byte[body+0x3f5]=([sub+0x3f4]>0) @0x140765929-39;
       byte[sub+5]=1 when [sub+0x418]==0 && byte==0 @0x140765940-51;
       byte[sub+0x41c] = ([sub+0x3f4] > prev [rsp+0x50]) @0x140765956-70.
     - Rising-edge broadcasts (al!=0): global!=0 && [body+0xdc0]==0 ->
       [body+0xdc0] = rand%40 + 40 (0x66666667 mul trick @0x14076599c-c4);
       [[body+0x208]+0xb8]!=0 -> esi = rand % that (u16 idiv
       @0x1407659dc-e7), per-peer 0x140231000(peer+0x108+0x18,
       edx=[body+0x218], r8b=2, r9b=lowbyte(esi)) @0x140765a34; elif
       [[body+0x208]+0xa8]!=0 -> same with r8b=1 @0x140765a47-9d
       (0x140231000 unclaimed, 180B, census E8x4).
     - State 7: template bit11==0 -> skip; global!=0 ->
       [body+0x3cc]=prev, [body+0x3c8]=7, zero/free @0x140765aad-b16.
     - Tail: [sub+0x3fc]=[sub+0x3f4] @0x140765b21-28; [body+0x3fc]=0
       (8B) @0x140765b2f-36; [body+0x404]=0 @0x140765b3a; sync call
       0x14078a670(rdx=r12, r8d=[sub+0x98], r9d=byte[sub+0x41c], stack
       [sub+0x3f4]/[sub+0x418]/[sub+0x404]/[sub+0x408]) @0x140765b7a-bb
       skipped when [sub+0x3f4]==xmm6 && [rsp+0x70]==[sub+0x404] &&
       ([holder+0xc78]==0 || [rsp+0x78]==[sub+0x418]) @0x140765b41-78
       (0x14078a670 unclaimed, 349B, census E8x3); release 0x1405451b0
       (holder+0x64d0, body) when [body+0x468]==0 && [body+0x460]==0 &&
       byte[body+0x3f5]==0 && byte[body+0x388]==0 @0x140765bc0-bf5.

- Proposed fixes: none applied (read-only; no patch proposed; the
  7632d0 body itself shows no proven bug this session). Perf/bug-shaped
  notes for a human / B lane (no change without counts):
  (a) Cost shape: sole caller is the giant tick 0x1407425a0
      @0x1407461fe. Per call: phase A scans the seat ring with a divl
      per elem, phase A2 scans the terrain ring (4-unrolled + remainder,
      divl per elem), phase D scans holder ring + marker ring + sub-ring
      -- 24 div sites total in-body. If this runs per creature per tick,
      cost scales with seat/terrain/marker counts; recorded as the
      profile target, no counts available statically.
  (b) [sub+0x418] ratchet @0x14076587f-af: once >301, stores
      max(301, old+floor_float(xmm7*100)) -- the value can only stay >=301
      on this path (floor term can push it down to exactly 301 but not
      below; only the phase-D head @0x140764956-ba4 moves it -1/tick back
      toward the range). Recorded as written; whether the one-way
      threshold is intended (e.g. permanent counter) is B's judgement.
  (c) Forward-row head @0x14076336d-405 multiplies the [body+0x08..0x38]
      terms by 0.0 (xorps'd xmm2), so phase A/C dot gates use only
      -[body+0x48/50/58]. If that matrix row is ever non-identity at
      runtime the gates silently ignore it. Recorded as observed (likely
      compiler-folded zero coeffs; unverified).
  Standing proposals unchanged (s13 sea-floor copy, s17-20 dims
  clamp, s24/s25 list0 alloc count 4, s66 shape clamp), all pending
  human review.

- Exact next steps for the following session:
  1. PARKED (do not re-census, needs Ghidra/dynamic worker):
     host+0x12200 drain, body+0x238 consumer, entry+0x178 reader.
     hf+0xc8 CLOSED (s37/s38). body+0x510/+0x528 lifecycle
     CLOSED (s40). Cell install path CLOSED (s41). Tile
     scatter/create chain CLOSED (s42). Overlap scan 8e2570
     CLOSED (s43+s44). Tile-grid wrappers + payload CLOSED
     (s45). Payload owner + codec tail CLOSED (s46).
     852eb0 remainder + factory table + getter census
     CLOSED (s47). Delegate helpers (66) + builders
     22cf40/22f470 CLOSED (s48). Ctor 21f920 + queue helpers
     + E-band slot0s CLOSED (s49). 852eb0-sender codec set
     + 22d250 + handler 783450 CLOSED (s50). Neighbouring
     slot0s 221250/2212d0 + inventory makers
     22fe80/22ff70/225020 + handler 783690 CLOSED (s51).
     Slot0 221470 + wire5/8/11 census + handler 779630
     CLOSED (s52). Slot0 run + sync_item_slot + makers +
     editor dims trace CLOSED (s53). 779630 callees +
     wire48/51 shapes CLOSED (s54). Paired-find 52b130
     (tags 186/187) CLOSED (s55). Formatter 751d70
     (CORRECTED name) + handler 77d860 (wire 13) +
     c_event_logic_to_game base vt CLOSED (s56). Derived vt
     0x140b7c070 (set_interactable_label, id 47) + helpers
     7690f0/544700 CLOSED (s57). Shared entry 53f3d0 +
     sit/unsit notify family (6 twins) + tooltip payload
     751cf0 / vt 0x140b15750 (id 23) CLOSED (s58). Sit-side
     sibling 769340 + apply-side 53e000 (head) + seat-scan
     driver 769590 + helpers 53d950/540260/540430/544670 +
     ring wrappers 5d3d40..5d4100 + tooltip slot0 794e80
     CLOSED (s59). Apply middle 53e000 (FULL) + disconnect
     middle 53d950 (FULL) + neighbours 769710/7699c0/769f20 +
     pilot-seat-labels vt (id 22) + leave-wardrobe vt
     CLOSED (s60). 769710 callees 543f20/541bf0/542640/540e60
     + 7699c0 callees 34bad0/34c1d0/34c390 + driver window
     7632d0 (head) CLOSED (s61). Shared pose helpers
     543200/50c310/50d890/50d800 CLOSED (s62). Wrapper
     50c2c0 (creature vt slot37) + 34bad0 idx>=5 joins
     CLOSED (s63). Creature vt slot39 50c8b0 (+ convert helper
     note) CLOSED (s64). 56B group record rest fields (+0x04..0x37)
     + writer 2cd680 field map + slot87 reader 2cdf10 CLOSED (s65).
     Surface shape bounds CLOSED (s66) -- fix pending J/human.
     Surface sibling fields CLOSED (s67). Surface130 exchange
     source CLOSED (s68). Tile leaves 571690 (blend FULL) +
     570380 (broadcast exchange, CORRECTION to 570ba0 note) +
     575340 (marker scan/queue) + 5723a0 (holder height points)
     CLOSED (s69). Patch sampler 5709a0 census (2 callers, exact)
     + body framing corrections + 575340 maker 22f9c0 (wire54
     purchase-fuel construction) CLOSED (s70). Driver 7632d0
     (FULL body: phases A/A2/B/C/D) CLOSED (s71). Do not re-open
     without new evidence.
  2. G/A/B/F/J handoffs outstanding (s30/s33/s34/s39/s41/s66/s67)
     unchanged -- await responses. New s71 note for B: 7632d0
     full decode (e71 dump) incl. phase-D vitals + the two
     event makers (tag6 vt 0x140aff198 slot0 0x14021e870 --
     name B/F; tag56 vt 0x140b64af0 shared codec per s50) and
     unclaimed callees 230ef0/231000/22ea60/78a670/5451b0/
     50b530/4e33a0/493960/17a3e0/8bba30 (E claims 7632d0 entry
     only; B/F own those). A's P46 site @0x1407637da confirmed
     in context (type-0x48 seat elem; no bound check in caller).
     Coordinate sea-floor fix (s13) with G unchanged.
  3. Still open: 49bb80 containers beyond decoded reset/clear
     fragments (B lane); definition+0x58 (B); dims clamp (s17-20)
     and list0 alloc (s24/25) pending human review; editor flag
     byte [[editor+0xe38]] writers (B lane, s32). Optional small
     E-lane follow-ups if wanted: name the small 7632d0 event
     makers (230ef0 260B / 231000 180B / 22ea60 181B) for F/G;
     trace editor+0x1588 ctx writers (needs Ghidra field-xref --
     B lane better placed, s53 parked).
     Restore PROGRESS-E sessions 1-12 if transcripts surface;
     keep appending (do not overwrite).

## 2026-12-09 17:55 UTC (session 72)

- What I looked at this session: FOCUS.md, ../GOAL.md, PROGRESS-E tail
  (sessions 60-71), SYMBOLS-E tail + REJECTED.txt + CONFLICTS.md.
  Took session 71's optional E-lane follow-up ("name the small 7632d0
  event makers 230ef0/231000/22ea60 for F/G") plus the 78a670 sync
  builder and the 5451b0 release callee. No Ghidra/REA per FOCUS;
  objdump + python/pefile (.pdata bounds, raw E8/E9/qword census,
  COL/TD RTTI parse) only. New scratch in worker-E/: e72_scan.py/
  e72_scan_out.txt, e72_makers_23xxxx.txt, e72_22ea60.txt,
  e72_78a670.txt, e72_5451b0.txt, e72_765ca0_tail.txt. Binary
  SHA-256 re-verified d854d69835917fc5... (full GOAL hash matches).
  SYMBOLS-E/TYPES-E session-72 blocks appended (incl. REJECTED/
  CONFLICTS re-assertions; last line wins).

- Concrete findings:

  1. **0x140230ef0 (260B): `s2c_sync_creature_state_make_and_push`.**
     .pdata 0x140230ef0..0x140230ff4 containing()==self (s72).
     Census: E8 x3 @0x140511804 (0x14050ee70), @0x140764257
     (0x1407632d0 Phase A2), @0x14085ce1d (0x140855e20 world tick);
     0 E9/qword/RIP-lea. Alloc 0x48 via 0x14095ca68; wire imm
     0xab (171) @+8 @0x140230f20; vt 0x140b608f0 (COL 0x140bc39e0
     sig=1 off=0 cd=0, TD 0x140ccacc0
     ".?AUc_server_to_client_event_sync_creature_state@@" -- name
     at TD+16, pefile-verified s72; s48 factory_make_sync_c
     reature_state 0x1408f9d50 shares this class, second
     construction path). Payload: edx->[+0x10] @0x140230f50;
     r8d->[+0x14] @0x140230f54; r9d->[+0x18] @0x140230f58
     (dword stores: +0x18 is a full dword, then the vec qwords at
     +0x20/+0x28/+0x30 overwrite +0x20..); stack arg5 vec ptr
     [rsp+0x60] 3 qwords -> @+0x20/+0x28/+0x30 @0x140230f5c-74;
     stack dwords [rsp+0x68]/[+0x70]/[+0x78]/[+0x80] ->
     @+0x38/+0x3c/+0x40/+0x44 @0x140230f78-97 (Phase A2 passes
     [body+0x3d4]/[3d0]/[470]/[488] there, vec = [body+0x3d8..]).
     Ring push: grow 0x1408e2260 @0x140230fb9, div slot store
     @0x140230fd6-dc. E claims maker entry + payload only; F/G
     own wire semantics.

  2. **0x140231000 (180B): `s2c_play_creature_sfx_make_and_push`.**
     .pdata 0x140231000..0x1402310b4 containing()==self (s72).
     Census: E8 x4 @0x14050b507 (0x14050b430), @0x14051173d
     (0x14050ee70), @0x140765a34/@0x140765a9d (0x1407632d0
     Phase D rising-edge); 0 E9/qword. Alloc 0x18; wire imm
     0xac (172) @+8 @0x140231032; vt 0x140b66310 (COL
     0x140bdb4c0 sig=1, TD 0x140ce07e0 ".?AUc_server_to_client_
     event_play_creature_sfx@@" verified s72; factory twin
     0x1408f9dc0 s48). Payload: edx->[+0x10] dword @0x14023104f;
     r8b->[+0x14] @0x140231053; r9b->[+0x15] @0x140231057 (byte
     stores; +0x14 zeroed as word first). Ring push grow
     0x1408e2260 @0x140231079. Phase D callers pass r8b=2/1
     (template [[body+0x208]+0xb8]/[+0xa8]!=0 branch, s71) and
     r9b=rand%(u16 count) low byte; 0x14050b430 passes r8b=1 and
     r9b=rand%[tmpl+0xa8] -- same shape, confirmed in dump
     e72 (0x14050b430 @0x14050b4ab-a5 stores rand%40+40 to
     [body+0xdc0] then broadcasts: a second copy of the s71
     rising-edge block, standalone fn). E claims entry only.

  3. **0x14022ea60 (181B): `s2c_recover_character_make_and_push`.**
     .pdata 0x14022ea60..0x14022eb15 containing()==self (s72).
     Census: E8 x4 @0x1405a20f2 (0x1405a1fb0), @0x140764f94
     (0x1407632d0 Phase D single-peer path), @0x140765f85
     (0x140765ca0), @0x14078a644 (0x14078a5d0 broadcast wrapper);
     0 E9/qword. Alloc 0x20; wire imm 0x65 (101) @+8
     @0x14022ea97; vt 0x140b77d20 (COL 0x140bc6bf0 sig=1, TD
     0x140cca0e0 ".?AUc_server_to_client_event_recover_characte
     r@@" verified s72). Payload: edx->[+0x10] @0x14022eab3;
     xmm2 f32->[+0x14] @0x14022eab7 (Phase D: xmm2=0.0 @0x140764f94
     wrapper; 0x140765ca0 caller passes xmm7 -- verified
     @0x140765f7f movaps %xmm7,%xmm2); r9b->[+0x18] byte
     @0x14022eabd. Ring push grow 0x1408e2260 @0x14022ead9.
     Neighbours in the same maker block decoded for context
     (NOT claimed): 0x14022e9c0 wire 0x64/100 kill_character
     vt 0x140b582f0 (TD ".?AUc_server_to_client_event_kill_
     character@@"), 0x14022eb20 wire 0x34/52
     add_vehicle_physics_contact vt 0x140baf030 (never reached
     by 765ca0: its callers @0x140765f85 is 22ea60, the single
     @0x140765f98-0x140765fd6 path inlines wire 0x38/56 vt
     0x140b64af0 via 0x140236ed0 when global==0 -- the s71
     global==0 twin CONFIRMED in 765ca0 dump e72_765ca0_tail).

  4. **0x14078a670 (349B): per-peer `sync_character_health`
     broadcast builder (INLINE, no maker fn).** .pdata
     0x14078a670..0x14078a7cd containing()==self (s72).
     Census: E8 x3 @0x140765bbb (0x1407632d0 Phase D sync),
     @0x140767081 (0x140765ca0), @0x140859686 (0x140855e20);
     0 E9/qword. Loop over the [r14+0x1c0 ring] (divl
     @0x14078a6e6): per peer rcx=[peer]+0x108->[rbx] queue;
     alloc 0x28 inline @0x14078a704; wire imm 0x67 (103) @+8
     @0x14078a714; vt 0x140b930c0 (COL 0x140bc3408 sig=1, TD
     0x140cddec0 ".?AUc_server_to_client_event_sync_character_
     health@@" verified s72 -- NOTE: s71 recorded the name
     truncated as "sync_character_heal"; full TD is
     sync_character_health). Payload: r8d->[+0x10] @0x14078a739;
     r9b->[+0x14] byte @0x14078a73d; xmm8 arg f32->[+0x18]
     @0x14078a741; r13d->[+0x1c] @0x14078a747; xmm7 arg
     f32->[+0x20] @0x14078a74b; xmm6 arg f32->[+0x24]
     @0x14078a750. Per-peer push: grow 0x1408e2260 on
     [rbx+0x18] @0x14078a774, div slot store @0x14078a78e-95.
     Stack-arg mapping at the Phase D site (re-derived s72):
     [rsp+0x20]=xmm2 (=[sub+0x3f4] via xmm2 @0x140765ba3),
     [rsp+0x28]=[sub+0x418] int, [rsp+0x30]=[sub+0x404] f32,
     [rsp+0x38]=[sub+0x408] f32 @0x140765b7a-bb; entry:
     xmm8=[rsp+0xa0]->+0x18, xmm7=[rsp+0xb0]->+0x20,
     xmm6=[rsp+0xb8]->+0x24, r13d=[rsp+0xa8]->+0x1c, so payload
     = {[sub+0x408]@+0x18, [sub+0x418]@+0x1c, [sub+0x404]@+0x20,
     [sub+0x3f4]@+0x24}. Wrapper 0x14078a5d0 (s72 inline dump:
     loops peers, rcx=[peer]+0x108+0x18, calls 22ea60 with
     edx=[rsp+0x60], xmm2=[rsp+0x68] f32, r9b byte [rsp+0x70])
     is the recover per-peer twin of 78a670's inline loop.
     765ca0 @0x140767081 passes [sub+0x418] edx, [sub+0x404]/
     [sub+0x408] xmm1/xmm0, byte [sub+0x41c] r9b -- same field
     set, second driver. E claims 78a670 entry + inline
     payload only; F/G own wire semantics.

  5. **0x1405451b0 (149B): `release_vehicle_links_on_body` -- the
     Phase D/Tail release call, now decoded** (s71 flagged it
     unclaimed). .pdata 0x1405451b0..0x140545245 containing()==
     self (s72, dump e72_5451b0.txt). Census: E8 x6
     @0x140540c62 (0x140540c20), @0x140545772 (0x140545700),
     @0x14076590b/@0x140765bf5 (0x1407632d0), @0x14077ec72
     (0x14077e920), @0x14077f99b (0x14077f7e0); 0 E9/qword.
     Args: rcx=ctx (rdi), rdx=body (rbx). Body: if
     [body+0x460]!=0 -> clear_vehicle_link_slot_460_and_repose
     0x140541bf0 @0x1405451ca (s61 line); if [body+0x468]!=0 ->
     0x140543460(ctx, [body+0x468], 0) @0x1405451e1 (unclaimed
     3rd clear twin, NOT decoded s72 -- do not re-claim here);
     if [body+0x350]!=0: vcall *0xf0 on [body+0x358] @0x1405451fa
     -> rax!=0 -> 0x1405430b0(ctx, body) @0x14054520b (second
     0x358-clear twin, unclaimed); then vcall *0xa0 on
     [+0x358] @0x140545224 -> rax!=0 -> clear_vehicle_link_
     slot_358 0x140543f20 @0x140545235 (s61). It is the single
     choke point for the +0x350/+0x358/+0x460/+0x468 link set:
     7632d0 calls it twice (Phase D @0x14076590b mid-vitals
     rising-edge-clear context, Tail @0x140765bf5 when
     460/468 null + bytes 3f5/388==0). E claims entry +
     dispatch shape only; B owns the 543460/5430b0 twins.

  6. **REJECTED/CONFLICTS re-verification (no new names).**
     (a) REJECTED.txt SYMBOLS-E.txt:383 (0x140790f26 inside
     0x140790850): STILL PRESENT in REJECTED.txt at s72 start,
     but ALREADY CORRECTED in SYMBOLS-E -- line 393 (s29,
     last-line-wins) and the s59 CORRECTION line 674 both
     re-assert dispatch_game_to_logic_event at 0x140790850 and
     note 0x140790f26 is the type45 case body inside it.
     Body re-verified s72: 0x140790850 is the .pdata owner
     (containing()==self, SYMBOLS-B:47 15375B); no new line
     appended here beyond this note -- the fix is in-file at
     lines 393/674, and a human/check-in should be told the
     REJECTED entry is stale (a definitionally-identical
     re-assert line at 0x140790f26 was NOT added because the
     validator rejects any entry-point inside another fn).
     (b) CONFLICTS.md 0x14008fcf0: E return_null_stub (SYMBOLS-E
     :218, 3B xor eax,eax;ret body re-verified s72
     @0x14008fcf0-f2) vs F event_base_get_code_zero
     (SYMBOLS-F:37). J concurs with E (SYMBOLS-J:225
     return_null_stub). Body is a generic null-return stub
     used as slot1 of event bases AND as the default slot for
     64/65 vehicle-component vtables (s13 census) -- F's name
     is event-specific; E's evidence (component-default use)
     supports return_null_stub. Re-asserted in SYMBOLS-E s72;
     settlement left to overrides.txt (not in E's gift).
     (c) CONFLICTS.md 0x14017b3b0: B ptr_value_get (SYMBOLS-B:20)
     vs E deref_first_qword (SYMBOLS-E:202). Body re-verified
     s72: mov (%rcx),%rax; ret @0x14017b3b0-0x14017b3b4 (4B,
     no .pdata). Neither name is wrong; B's is shorter and
     matches the ptr-getter shape. E does not contest here --
     recorded as written, last-line-wins stands for B; E's
     line 202 remains as the s72 re-assertion of body facts.

- Proposed fixes: none applied (read-only; no patch proposed).
  Perf/bug-shaped notes for a human / F/G lane (no change
  without counts):
  (a) Every 7632d0 Phase A2/A2-broadcast tick and every Phase D
      rising-edge allocates a fresh event object per peer
      (0x140230ef0 alloc 0x48 + ring push with a divl slot
      store per peer; 0x140231000 alloc 0x18 per peer;
      0x14022ea60 alloc 0x20 per peer; 0x14078a670 alloc 0x28
      per peer) -- allocation rate scales with creature count
      x peer count x tick rate on the sit/vitals broadcast
      paths. Profile target only; the Phase D sync already
      gates on unchanged-check @0x140765b41-78 (s71), and
      Phase A2 gates on global+flags -- whether the per-tick
      allocation is intentional (event objects are consumed
      downstream) is F/G's judgement.
  (b) 0x140765f98-0x140765fd6 (in 765ca0, the global==0 twin of
      the Phase D state-3 event): allocs wire 0x38/56 vt
      0x140b64af0 with [+0x10]=r14d, [+0x14]=edx(0), byte
      [+0x18]=1, enqueued via 0x140236ed0(&[rbx+0x340]) -- the
      exact s71 Phase D global==0 shape but with the second
      dword zeroed unconditionally (xor edx,edx @0x140765fae
      stored @0x140765fc5) rather than the marker-chain id.
      Recorded as observed; whether the zero is correct for
      the 765ca0 (death-screen) driver is A-lane's (765ca0 is
      A's creature_tick_death_screen_update).

- Exact next steps for the following session:
  1. PARKED (do not re-census, needs Ghidra/dynamic worker):
     host+0x12200 drain, body+0x238 consumer, entry+0x178 reader.
     hf+0xc8 CLOSED (s37/s38). body+0x510/+0x528 lifecycle
     CLOSED (s40). Cell install path CLOSED (s41). Tile
     scatter/create chain CLOSED (s42). Overlap scan 8e2570
     CLOSED (s43+s44). Tile-grid wrappers + payload CLOSED
     (s45). Payload owner + codec tail CLOSED (s46).
     852eb0 remainder + factory table + getter census
     CLOSED (s47). Delegate helpers (66) + builders
     22cf40/22f470 CLOSED (s48). Ctor 21f920 + queue helpers
     + E-band slot0s CLOSED (s49). 852eb0-sender codec set
     + 22d250 + handler 783450 CLOSED (s50). Neighbouring
     slot0s 221250/2212d0 + inventory makers
     22fe80/22ff70/225020 + handler 783690 CLOSED (s51).
     Slot0 221470 + wire5/8/11 census + handler 779630
     CLOSED (s52). Slot0 run + sync_item_slot + makers +
     editor dims trace CLOSED (s53). 779630 callees +
     wire48/51 shapes CLOSED (s54). Paired-find 52b130
     (tags 186/187) CLOSED (s55). Formatter 751d70
     (CORRECTED name) + handler 77d860 (wire 13) +
     c_event_logic_to_game base vt CLOSED (s56). Derived vt
     0x140b7c070 (set_interactable_label, id 47) + helpers
     7690f0/544700 CLOSED (s57). Shared entry 53f3d0 +
     sit/unsit notify family (6 twins) + tooltip payload
     751cf0 / vt 0x140b15750 (id 23) CLOSED (s58). Sit-side
     sibling 769340 + apply-side 53e000 (head) + seat-scan
     driver 769590 + helpers 53d950/540260/540430/544670 +
     ring wrappers 5d3d40..5d4100 + tooltip slot0 794e80
     CLOSED (s59). Apply middle 53e000 (FULL) + disconnect
     middle 53d950 (FULL) + neighbours 769710/7699c0/769f20 +
     pilot-seat-labels vt (id 22) + leave-wardrobe vt
     CLOSED (s60). 769710 callees 543f20/541bf0/542640/540e60
     + 7699c0 callees 34bad0/34c1d0/34c390 + driver window
     7632d0 (head) CLOSED (s61). Shared pose helpers
     543200/50c310/50d890/50d800 CLOSED (s62). Wrapper
     50c2c0 (creature vt slot37) + 34bad0 idx>=5 joins
     CLOSED (s63). Creature vt slot39 50c8b0 (+ convert helper
     note) CLOSED (s64). 56B group record rest fields (+0x04..0x37)
     + writer 2cd680 field map + slot87 reader 2cdf10 CLOSED (s65).
     Surface shape bounds CLOSED (s66) -- fix pending J/human.
     Surface sibling fields CLOSED (s67). Surface130 exchange
     source CLOSED (s68). Tile leaves 571690 (blend FULL) +
     570380 (broadcast exchange, CORRECTION to 570ba0 note) +
     575340 (marker scan/queue) + 5723a0 (holder height points)
     CLOSED (s69). Patch sampler 5709a0 census (2 callers, exact)
     + body framing corrections + 575340 maker 22f9c0 (wire54
     purchase-fuel construction) CLOSED (s70). Driver 7632d0
     (FULL body: phases A/A2/B/C/D) CLOSED (s71). Event makers
     230ef0 (wire171 sync_creature_state) + 231000 (wire172
     play_creature_sfx) + 22ea60 (wire101 recover_character) +
     inline sync builder 78a670 (wire103 sync_character_health)
     + release choke 5451b0 CLOSED (s72). Do not re-open
     without new evidence.
  2. G/A/B/F/J handoffs outstanding (s30/s33/s34/s39/s41/s66/s67)
     unchanged -- await responses. New s72 notes:
     (a) REJECTED.txt SYMBOLS-E:383 entry is STALE -- already
     corrected at SYMBOLS-E lines 393/674 (a human should
     clear it; no new 0x140790f26 line is possible, the
     validator rejects in-function addresses).
     (b) CONFLICT 0x14008fcf0: E return_null_stub re-asserted
     (J concurs); F event_base_get_code_zero is event-specific
     but the stub is the component-default (64/65 vtables) --
     human/overrides.txt to settle. CONFLICT 0x14017b3b0:
     E records body facts, does not contest B ptr_value_get.
     (c) 5451b0 twins 543460 (+0x468 clear) and 5430b0
     (0x358 clear *0xf0 gate) left unclaimed for B -- small
     (both < 300B per census shape) if a future E session
     wants them; 765ca0 note (b) above for A.
     Coordinate sea-floor fix (s13) with G unchanged.
  3. Still open: 49bb80 containers beyond decoded reset/clear
     fragments (B lane); definition+0x58 (B); dims clamp (s17-20)
     and list0 alloc (s24/25) pending human review; editor flag
     byte [[editor+0xe38]] writers (B lane, s32). Optional
     small E-lane follow-ups if wanted: the neighbouring
     makers in the 22e9c0/22eb20/230e50/2310c0/231170 block
     (wire100 kill_character / wire52 physics-contact /
     wire165 wildlife_enabled / wire173 mineral_deposit /
     wire174 tree_velocity -- same ring-push shape, one
     objdump each); 543460/5430b0 twins. Restore
     PROGRESS-E sessions 1-12 if transcripts surface;
     keep appending (do not overwrite).

## 2026-12-09 18:06 UTC (session 73)

- What I looked at this session: FOCUS.md, ../GOAL.md, PROGRESS-E sessions
  13-72 (sessions 1-12 still missing from this file; in-dir
  worker-E/PROGRESS-E.md still absent), SYMBOLS-E (745 lines
  pre-session) / TYPES-E tails, REJECTED.txt (4 lines unchanged: B x2,
  E stale s27 line long-fixed s29/s59, K x1), CONFLICTS.md (rows at
  lines 10/15 for 0x14008fcf0 and 0x14017b3b0 only; no row for
  0x1404a1bf0). Cross-checked SYMBOLS-J:232 claims 0x1404a1bf0 as
  `physics_scene_collider_add_and_register` (4585B "spatial-grid
  collider builder (NOT a component tick)" -- same callee list, same
  two callers). Took the E-lane question that reading raises: is
  0x1404a1bf0's job collider insertion or voxel damage? Fresh full
  dump (0x1404a1bf0-0x1404a2dd9, 4585B, containing()==self via
  parse_pe; 0x1404a2de0 = 1958B also re-verified) + raw rel32 census
  + float-global decode + both caller windows. Parked items
  (host+0x12200 drain, body+0x238 consumer, entry+0x178 reader)
  deliberately NOT taken. No Ghidra/REA per FOCUS. Binary SHA-256
  re-verified d854d69835917fc538e1a47216679729d26550ac96f94fead69109d8480c86e0
  (sha256sum this session start).
  New scratch in /root/stormworks-re/worker-E/: e73_4a1bf0_full.txt,
  e73_scan.py/_out.txt, e73_4a18d2_ctx.txt.
  SYMBOLS-E/TYPES-E session-73 blocks appended (1 new function line
  0x1404a1bf0 + 1 addendum 0x1404a2de0 -> 747 total; every address
  containing()==self verified programmatically).

- Concrete findings:

  1. **0x1404a1bf0 DECODED: REMOTE voxel-damage applier (J's collider
     reading is its subordinate step, not its identity).** 4585B,
     containing()==self; raw census: E8 x2 (@0x140863cd2 dispatcher
     case 0x35, @0x1404a18d2 in 0x1404a0c40), 0 E9/qword. Arg shape
     (rcx=rdi body, rdx saved [rbp+0xc8], r8 saved [rbp+0xb8], r9=rbx
     ctx, stack [rsp+0x20..0x50]): dispatcher case 0x35 tail verified
     this session (@0x14086373-0x140863cd2: vehicle via 0x14054c8a0,
     gate 0x1405493d0, count check, body via 0x1408bac00 @0x140863c53,
     optional 0x1404a19d0 when [payload+0x2c]!=0 @0x140863c60-6e,
     then rcx=body rdx=r14(old rsi payload+0x18)
     r8=game+0x16da8 r9=game+0x133e0, stack args [payload+0x10/
     +0x14/+0x24/+0x28/+0x2c/+0x2d] -- the s27 tag-0x35 payload map).
     Body structure:
     - Phase 0 (only when [body+0x13b0]==0, @0x1404a1d89-eb7): two
       rand 0x1409b379c draws; damage arg xmm15=[rbp+0x8c878] compared
       vs 2000.0 (0x140bb4cfc) @0x1404a1dc4 -> either
       0x14028b2e0(ctx,local,r8=&body+0x14c0?,r9=&world) with stack
       floats {50.0 (0x140bb4bc8), 200.0 (0x140bb4c60)} resp.
       {10.0 (0x140bb4ad4), 50.0} -- a one-shot debris/effect spawn
       gated by counter 0x13b0, set to 10 @0x1404a1eb7. 0x14028b2e0
       head verified s73: clamps its float arg to [0,1]
       ([0x140bb434c]=1.0) then walks the 0x1408e15a0 tree -- debris
       spawn, not a collider insert (B owns its body).
     - Damage-scaled voxel radius: [0x140bb5370] = -4.0f (bytes
       0xc0800000 verified s73) x xmm15 damage @0x1404a1fbd ->
       int -> radius=clamp(1-that,0,16) @0x1404a1fce-fe2, stored
       [rsp+0x74]. THIS is the s9/s13 "radius=clamp(16,1-(int)
       (damage*[0x140bb5370]))" attribution -- it lives HERE, in
       4a1bf0, not in 4a2de0 (whose SYMBOLS-E line carries the same
       shorthand; corrected s73 addendum).
     - Voxel grid: world-ish float3 (stack [rbp+0xe0..0xf0]) ->
       int3 cell via *4.0 (0x140bb4728 f64) + 0.5 (0x140bb4580) floor
       0x1409d9728 + *0.25 (0x140bb4518) twice @0x1404a1eeb-fa8 ->
       locals [-0x80/-0x70/+0x98](rbp). Triple loop over the
       (2r+1)^3 cube (r=clamped radius, imul 0x21 index math):
       per cell tree lookup 0x1408e15a0 @0x1404a2206 (tree at
       body+0x3a8+quad) AND @0x1404a2438 (tree at body+0xf98);
       cell hit -> component ptr ([rax]) -> owner check
       ([comp->vt+0x8]>0, [def+0x2ac]==0 @0x1404a2a17-2f) ->
       dedup list append into local ring [-0x30](rbp) (grow
       0x1408e14a0 @0x1404a2296, 24B records {comp ptr, dist2,
       -dx,-dy,-dz}) or min-dist update @0x1404a2300-224.
     - Per-component damage loop @0x1404a251e-26d8 (countedi from
       dedup ring): gate [elem+0x8]<5 @0x1404a254b (jae skip);
       slot81 *0x288 @0x1404a255f / slot82 *0x290 @0x1404a258f voxel
       bounds + origin adds (same 0x14032b3e0/0x14032b400 bodies J
       cites); overall bbox union @0x1404a25b8-2628; per-elem:
       sqrt(dist2+0.5)floor @0x1404a264e-66e -> k = (R - that)/3
       (0x55555556 mul trick @0x1404a2676-8b, cmovs clamp0);
       slot *0x20 (comp, k + [comp+0x8]) @0x1404a2698 (damage-int
       setter -- J's "[elem vtable+0x20] (elem,type+idx)" is this);
       then ctx vcall *0x10 @0x1404a26ca (rcx=[rbp+0xa0] ctx, r8=
       &comp+0x18, edx=[comp+...] -- J's "[ctx vtable+0x10]" is this).
     - Collider-register tail (gated): only when bbox count!=0 AND
       byte [rbp+0x8c888]!=0: alloc 0x90 @0x1404a277e, zero-init,
       0x3f800000 @+0x50, register via 0x1403050c0 @0x1404a2859 into
       tree at [ctx+0x1178] (0x1408cdf80 @0x1404a2771 + push
       0x1408ce210 @0x1404a27e7), then "damaged-cell enumerate"
       0x1404a4ee0 @0x1404a2898 (bx) with the union bbox. THE
       COLLIDER STEP IS REAL but subordinate and gated (one byte);
       it is not the fn's purpose.
     - Drain loop @0x1404a2d04-39: per dedup record (div-mod slot),
       copy {qword, dword} 12B to stack, `call
       0x1404a5410` @0x1404a2d31 (rcx=body [rbp+0x28], rdx=ctx arg,
       r8=&record). 0x1404a5410 is E's
       `vehicle_body_register_damaged_voxel` (s40: dedup-insert +
       immediate build 0x1404a5a10 + install 473410 + rollback) --
       i.e. 4a1bf0's EXIT is mesh rebuild of every damaged cell.
     - Second caller (internal @0x1404a18d2 in 0x1404a0c40, dump
       e73_4a18d2_ctx.txt): gated on a float >0 ([rsi+rbx*8+0x1c] vs
       xmm12, jbe skip @0x1404a1886-8a), stack args from
       [rbp+0x3e8/3e0/58] + [rsi+rbx*8+0x20] -- a vehicle-damage tick
       path inside the same TU (B lane owns 0x1404a0c40 body).
     CONCLUSION: 0x1404a1bf0 is `vehicle_body_apply_remote_voxel_damage`
     (E name s73): damage -> voxel cube -> per-component damage-int
     -> bbox collider register (gated) -> enumerate -> register-
     damaged-voxel mesh rebuild per hit. J's collider name describes
     the gated middle step only; E claims entry + full arg map.
     CONFLICTS.md has no 0x1404a1bf0 row yet (s73) -- this entry is
     the evidence for a human to settle it; J's line is not edited.

  2. **0x1404a2de0 census re-verified (unchanged): E8 x2**
     (@0x1407334d2 in 0x1407330e0 Lua repair branch, @0x14077ae1f in
     0x14077ac70), 0 E9/qword -- both repair-side, NOT the remote
     path. The s9 SYMBOLS-E:224 line's "radius=clamp(16,1-(int)
     (damage*[0x140bb5370]))" phrase belongs to 4a1bf0 (finding 1);
     4a2de0's own radius comes from its stack float arg (s73
     addendum corrects the attribution without touching the body
     decode, which stands on the lost s9 dumps). 4a2de0's phase4
     dedup-insert into [body+0x528] + immediate 0x1404a5410 calls
     (s40 finding 2: @0x1404a34d5 in 4a2de0) remain as recorded.

  3. **Perf/bug notes for a human (no change without counts):**
     (a) The (2r+1)^3 triple loop with a 0x1408e15a0 tree lookup
         (divl) per cell at r=clamp(1+4*damage,0,16): worst case
         33^3 = 35,937 lookups per remote damage event, plus the
         second tree probe per cell. Damage events are network
         events (tag 0x35) -- a burst of large-damage events is
         O(events x cells) -- profile target only; the r<=16 clamp
         bounds it, no unbounded shape found.
     (b) The gated collider-register tail runs the 0x1404a4ee0
         enumerate (s32: O(cells x records) linear dedup) over the
         union bbox EVERY qualifying event -- same quadratic shape
         as s32, now on the network damage path too (not editor
         only). Flagged for profiling; no change proposed.

- Proposed fixes: none applied (read-only; no patch proposed; no bug
  found in 4a1bf0/4a2de0 this session). Documentation corrections
  only: the 4a1bf0 identity (finding 1) + the radius attribution
  (finding 2). Standing proposals unchanged (s13 sea-floor copy,
  s17-20 dims clamp, s24/s25 list0 alloc count 4, s66 shape clamp),
  all pending human review.

- Exact next steps for the following session:
  1. PARKED (do not re-census, needs Ghidra/dynamic worker):
     host+0x12200 drain, body+0x238 consumer, entry+0x178 reader.
     hf+0xc8 CLOSED (s37/s38). body+0x510/+0x528 lifecycle
     CLOSED (s40). Cell install path CLOSED (s41). Tile
     scatter/create chain CLOSED (s42). Overlap scan 8e2570
     CLOSED (s43+s44). Tile-grid wrappers + payload CLOSED
     (s45). Payload owner + codec tail CLOSED (s46).
     852eb0 remainder + factory table + getter census
     CLOSED (s47). Delegate helpers (66) + builders
     22cf40/22f470 CLOSED (s48). Ctor 21f920 + queue helpers
     + E-band slot0s CLOSED (s49). 852eb0-sender codec set
     + 22d250 + handler 783450 CLOSED (s50). Neighbouring
     slot0s 221250/2212d0 + inventory makers
     22fe80/22ff70/225020 + handler 783690 CLOSED (s51).
     Slot0 221470 + wire5/8/11 census + handler 779630
     CLOSED (s52). Slot0 run + sync_item_slot + makers +
     editor dims trace CLOSED (s53). 779630 callees +
     wire48/51 shapes CLOSED (s54). Paired-find 52b130
     (tags 186/187) CLOSED (s55). Formatter 751d70
     (CORRECTED name) + handler 77d860 (wire 13) +
     c_event_logic_to_game base vt CLOSED (s56). Derived vt
     0x140b7c070 (set_interactable_label, id 47) + helpers
     7690f0/544700 CLOSED (s57). Shared entry 53f3d0 +
     sit/unsit notify family (6 twins) + tooltip payload
     751cf0 / vt 0x140b15750 (id 23) CLOSED (s58). Sit-side
     sibling 769340 + apply-side 53e000 (head) + seat-scan
     driver 769590 + helpers 53d950/540260/540430/544670 +
     ring wrappers 5d3d40..5d4100 + tooltip slot0 794e80
     CLOSED (s59). Apply middle 53e000 (FULL) + disconnect
     middle 53d950 (FULL) + neighbours 769710/7699c0/769f20 +
     pilot-seat-labels vt (id 22) + leave-wardrobe vt
     CLOSED (s60). 769710 callees 543f20/541bf0/542640/540e60
     + 7699c0 callees 34bad0/34c1d0/34c390 + driver window
     7632d0 (head) CLOSED (s61). Shared pose helpers
     543200/50c310/50d890/50d800 CLOSED (s62). Wrapper
     50c2c0 (creature vt slot37) + 34bad0 idx>=5 joins
     CLOSED (s63). Creature vt slot39 50c8b0 (+ convert helper
     note) CLOSED (s64). 56B group record rest fields (+0x04..0x37)
     + writer 2cd680 field map + slot87 reader 2cdf10 CLOSED (s65).
     Surface shape bounds CLOSED (s66) -- fix pending J/human.
     Surface sibling fields CLOSED (s67). Surface130 exchange
     source CLOSED (s68). Tile leaves 571690 (blend FULL) +
     570380 (broadcast exchange, CORRECTION to 570ba0 note) +
     575340 (marker scan/queue) + 5723a0 (holder height points)
     CLOSED (s69). Patch sampler 5709a0 census (2 callers, exact)
     + body framing corrections + 575340 maker 22f9c0 (wire54
     purchase-fuel construction) CLOSED (s70). Driver 7632d0
     (FULL body: phases A/A2/B/C/D) CLOSED (s71). Event makers
     230ef0 (wire171) + 231000 (wire172) + 22ea60 (wire101) +
     inline sync builder 78a670 (wire103) + release choke
     5451b0 CLOSED (s72). Remote damage applier 4a1bf0 FULL +
     radius attribution correction to 4a2de0 CLOSED (s73).
     Do not re-open without new evidence.
  2. G/A/B/F/J handoffs outstanding (s30/s33/s34/s39/s41/s66/s67)
     unchanged -- await responses. New s73 note for J:
     0x1404a1bf0 identity adjudicated (remote voxel-damage applier;
     collider register is its gated middle step) -- evidence above
     for a human/CONFLICTS entry; J's SYMBOLS-J:232 line is not
     edited by E. The 0x14028b2e0 debris spawn (phase 0) is
     unclaimed -- B/F may want it. Coordinate sea-floor fix (s13)
     with G unchanged.
  3. Still open: 49bb80 containers beyond decoded reset/clear
     fragments (B lane); definition+0x58 (B); dims clamp (s17-20)
     and list0 alloc (s24/25) pending human review; editor flag
     byte [[editor+0xe38]] writers (B lane, s32). Optional small
     E-lane follow-ups if wanted: the neighbouring makers in the
     22e9c0/22eb20/230e50/2310c0/231170 block (wire100
     kill_character / wire52 physics-contact / wire165
     wildlife_enabled / wire173 mineral_deposit / wire174
     tree_velocity -- same ring-push shape, one objdump each);
     543460/5430b0 twins (s72 left to B).
     Restore PROGRESS-E sessions 1-12 if transcripts surface;
     keep appending (do not overwrite).
