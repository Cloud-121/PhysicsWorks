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
