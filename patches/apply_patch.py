#!/usr/bin/env python3
"""Apply/revert the PhysicsWorks performance patch for stormworks64.exe.

Two in-place, reversible byte hunks, relocated and re-verified against the
build this patch targets (SHA-256 EXPECTED_SHA256 below); see patches/README.md
for the evidence mapping from the originally analysed build.

Usage:
    python3 patches/apply_patch.py <stormworks64.exe>                 # check only
    python3 patches/apply_patch.py <stormworks64.exe> --apply         # patch in place (makes .pre-patch.bak)
    python3 patches/apply_patch.py <stormworks64.exe> --apply --output <copy>
    python3 patches/apply_patch.py <stormworks64.exe> --revert        # undo, in place

Exit codes: 0 ok / already in desired state, 2 byte-pattern mismatch,
3 refusing (unknown hash without --allow-unknown-hash, or read-only target).
"""
import argparse
import hashlib
import os
import struct
import sys
from dataclasses import dataclass
from pathlib import Path

# Build the hunks below were relocated and verified against (2026-12-09 install).
EXPECTED_SHA256 = "ef7b6b1e688d13a0a8aeb70155ec972a36719deb0277d8540d4930af50e04df5"

# GOAL.md hard constraint: the read-only analysis copy is never modified in place.
READONLY_PREFIX = "/root/stormworks-re/game"


class PatchError(Exception):
    pass


@dataclass(frozen=True)
class Hunk:
    """One byte replacement at a VA. `context` spans are verify-only (must match
    in both states); they are never written."""
    name: str
    va: int
    old: bytes
    new: bytes
    description: str
    context: tuple = ()  # tuple[tuple[int, bytes], ...]
    disabled: bool = False  # excluded from default apply/revert; still usable via --only

    def __post_init__(self):
        if len(self.old) != len(self.new) or self.old == self.new:
            raise PatchError(f"hunk {self.name}: old/new must be equal-length and differ")


# 1) Lua arg-queue push_back growth floor 32 -> 4.
#    fn 0x140936410 (201 bytes, same size as the analysed build's 0x1408d5520):
#      lea edx,[r8+r8]          ; 2*cap
#      mov eax,0x20             ; <- floor, patched to 4
#      cmp edx,eax / cmovb edx,eax   ; newcap = max(2*cap, floor)
#    The resize helper (0x14094a130) applies no clamp of its own.
HUNKS = (
    Hunk(
        name="argqueue_min_capacity",
        va=0x140936429,
        old=bytes.fromhex("438d1400 b820000000 3bd0 0f42d0"),
        new=bytes.fromhex("438d1400 b804000000 3bd0 0f42d0"),
        description="Lua arg-queue first allocation 32*0xb8=5888 B -> 4*0xb8=464 B (growth still doubles)",
    ),
    # 2) Dead pre-loop AABB build in render_push_elements_frustum_gated.
    #    fn entry 0x140891c00; dead call at +0x44 to aabb_compute (0x14018d380,
    #    1681 bytes, same size as analysed build's 0x140185020). Its result at
    #    rsp+0x90 is overwritten by the second call at 0x140891cdb before any read,
    #    and the count==0 path exits without reading it.
    Hunk(
        name="dead_aabb_call_nop",
        va=0x140891C44,
        old=bytes.fromhex("e837b78fff"),  # call 0x14018d380
        new=b"\x90" * 5,                 # nop x5
        description="NOP the dead pre-loop AABB build (result overwritten before read); saves one 1681-byte callee call per invocation",
        context=(
            (0x140891C21, bytes.fromhex("488d8c2490000000")),  # lea rcx,[rsp+0x90]
            (0x140891CDB, bytes.fromhex("e8a0b68fff")),        # second call 0x14018d380 (kept)
            (0x140891D0A, bytes.fromhex("e801d18fff")),        # plane-test call in the 6-plane loop (kept)
        ),
    ),
    # 3)+4) P41: inverted null guard in mm_network_api_process_session_objects
    #    (PROGRESS-A, asm-confirmed). Both holder-ring loops did
    #    `test rdx,rdx / je PROCESS / cmp [rdx+8],1 / ja SKIP / PROCESS: mov rdi,[rdx]`
    #    so a NULL holder jumped INTO processing and dereferenced address 0.
    #    The skip path is >127 bytes away, so `je SKIP` does not encode. Instead:
    #    `je +4` lands on the compare's branch with TEST's flags still live
    #    (CF=0), `cmp [rdx+8],2`, and `jae SKIP` (0f 83): null -> CF=0 -> skip;
    #    refcount>=2 -> CF=0 -> skip (primary holder, as before); refcount 0/1
    #    -> CF=1 -> process. Identical to the original for every non-null
    #    refcount; null holders now take the loop's inc/compare/continue path.
    Hunk(
        name="p41_host_null_guard",
        va=0x1401954D5,
        old=bytes.fromhex("740a 837a0801 0f87ca000000"),
        new=bytes.fromhex("7404 837a0802 0f83ca000000"),
        description="P41 (multiplayer crash): inverted null guard, host holder ring (api+0x108) - null holder now skips instead of dereferencing",
        context=(
            (0x1401954D2, bytes.fromhex("4885d2")),        # test rdx,rdx
            (0x1401954E1, bytes.fromhex("488b3a")),        # mov rdi,[rdx] (process head)
            (0x1401954E4, bytes.fromhex("4c8d7f40")),      # lea r15,[rdi+0x40] host mutex
            (0x1401955AB, bytes.fromhex("41ffc6")),        # skip: inc r14d
        ),
    ),
    Hunk(
        name="p41_client_null_guard",
        va=0x1401955E7,
        old=bytes.fromhex("740a 837a0801 0f87d0000000"),
        new=bytes.fromhex("7404 837a0802 0f83d0000000"),
        description="P41 (multiplayer crash): inverted null guard, client holder ring (api+0x120) - null holder now skips instead of dereferencing",
        context=(
            (0x1401955E4, bytes.fromhex("4885d2")),        # test rdx,rdx
            (0x1401955F3, bytes.fromhex("488b3a")),        # mov rdi,[rdx] (process head)
            (0x1401955F6, bytes.fromhex("4c8dbf10020000")),  # lea r15,[rdi+0x210] client mutex
            (0x1401956C3, bytes.fromhex("41ffc6")),        # skip: inc r14d
        ),
    ),
    # 5)+6) HIGH (PROGRESS-G sess52, exact bytes re-derived for this build):
    #    component/playlist Lua execution-limit hooks (>1000 ms) logged via
    #    OutputDebugStringA and then RESUMED the runaway callback forever.
    #    The micro hook in this same build (0x140348860) already does the right
    #    thing: set state=2, then raise via 0x1400a01f0(L, msg_buf), which
    #    unwinds to the pcall. These hunks transplant that exact tail shape
    #    (29 bytes, raise is noreturn so the frees/epilogue they overwrite are
    #    unreachable, mirroring the micro twin's int3 after its raise call):
    #      movl $2,[r14+STATE] ; lea rcx,msg_str16 ; call buf_getter (0x140183650)
    #      mov rdx,rax ; mov rcx,[r14+8] (L) ; call raise (0x1400a01f0)
    #    r14 = ctx ([rcx-8] at each hook head, callee-saved, live at the tail);
    #    STATE offsets verified in this build at the pcall-failure writers
    #    (comp movl $2,0x68(%rbx) @0x1403906e4; playlist movl $2,0x78(%rbx)
    #    @0x1405ff0a7). Effect: a >1000 ms component/playlist callback now
    #    errors once (state=2, existing error-ring handling queues it) instead
    #    of hanging the host session. Legitimately slow callbacks start
    #    erroring - that is the documented 1000 ms limit the hooks enforce.
    Hunk(
        name="hook_abort_component",
        va=0x1403905D9,
        old=bytes.fromhex("90 488b4dd8 4885c9 7409 e8a0456d00 4c897de0 488b4dc8 4885c9 7409 e8"),
        new=bytes.fromhex("41c74668 02000000 488d4dd8 e86630dfff 4889c2 498b4e08 e8fafbd0ff"),
        description="Lua hook abort (component): over-limit callback now sets state=2 and raises instead of resuming forever (limit raised to 30s by hook_limit hunks)",
        context=(
            (0x1403905D3, bytes.fromhex("ff15e77a7b00")),  # OutputDebugStringA call (kept, just before insert)
            (0x1403903F4, bytes.fromhex("412b4670")),      # sub eax,[r14+0x70] elapsed (limit imm itself is patched by hook_limit hunks)
            (0x140183650, bytes.fromhex("488b01c3")),      # str16 buf getter: mov (%rcx),%rax; ret
        ),
    ),
    Hunk(
        name="hook_abort_playlist",
        va=0x1405FEF96,
        old=bytes.fromhex("90 488b4de8 4885c9 7409 e8e35b4600 4c897df0 488b4dd8 4885c9 7409 e8"),
        new=bytes.fromhex("41c74678 02000000 488d4de8 e8a946b8ff 4889c2 498b4e08 e83d12aaff"),
        description="Lua hook abort (playlist): over-limit callback now sets state=2 and raises instead of resuming forever (limit raised to 30s by hook_limit hunks)",
        context=(
            (0x1405FEF90, bytes.fromhex("ff152a915400")),  # OutputDebugStringA call (kept, just before insert)
            (0x140183650, bytes.fromhex("488b01c3")),      # str16 buf getter
        ),
    ),
    # 7)+8) F-P12/P46: creature template_id from the network is used as an
    #    unchecked index (`table + 0x168*id`, lookup fn 0x14056e560 in this
    #    build - TLS guard, imul 0x168, NO count compare) by a non-privileged
    #    peer (applier case 0x26 is also ungated, cf. F-P1). spawn fn
    #    0x1405a5d60 saves r8d (template id) in ebp at +0x1c, checks the two
    #    host globals, then alloc+ctor+inserts BEFORE the lookup at +0xab.
    #    Fix: bounds-check ebp before allocation, trampolining via a dead
    #    int3/nopw pad cave (0x140a530b1, 31 B before the fn at 0x140a530d0;
    #    the 29 bytes used end before that fn). Cave order preserves the
    #    original semantics exactly: cmp/jae to the fn's existing
    #    `xor eax,eax` fail exit (0x1405a5e88, same path as the global gates),
    #    else the displaced incl/mov/alloc run verbatim and jmp back.
    Hunk(
        name="fp12_template_trampoline",
        va=0x1405A5D9F,
        old=bytes.fromhex("ff01 b9e8050000 e8ad4d4100"),
        new=bytes.fromhex("e90dd34a00 90909090909090"),
        description="F-P12 (multiplayer crash/DoS): bounds-check creature template_id >= 105 before alloc/insert (trampoline to cave)",
        context=(
            (0x1405A5D7C, bytes.fromhex("418be8")),        # mov ebp,r8d (template id save)
            (0x1405A5D85, bytes.fromhex("803d7695820000")),  # cmpb $0,global_aa
            (0x1405A5E0B, bytes.fromhex("e85087fcff")),    # call creature_template_lookup (kept)
            (0x1405A5E88, bytes.fromhex("33c0")),          # fail exit: xor eax,eax
        ),
    ),
    Hunk(
        name="fp12_template_cave",
        va=0x140A530B1,
        old=b"\xcc" * 21 + bytes.fromhex("66660f1f84000000"),
        new=bytes.fromhex("81fd69000000 0f83cb2db5ff ff01 b9e8050000 e88f7af6ff e9dd2cb5ff"),
        description="F-P12 cave: cmp ebp,105 / jae fail-exit / displaced incl+mov+alloc / jmp back",
        context=(
            (0x140A530CE, bytes.fromhex("0000 482bd1")),   # nopw tail + next fn head (untouched)
        ),
    ),
    # 9)-13) Tier-1 borrowed callback names (PROGRESS-G sess59 x3 + sess94 x2,
    #    re-derived minimal-diff for this build). Each hot resolver built its
    #    name str16 per tick/frame via reserve+memcpy and freed it after the
    #    call (onRender twice - the second build is dead). Replacement:
    #    borrowed header {buf=literal, len preset before the region, cap=0}
    #    + the resolver's own call_named setup/call/result-save verbatim
    #    (rel32 recomputed) + jmp over the free(s) to the original join
    #    ( queue-clear / result-test ), cc-padded to the region end. All
    #    surrounding code (queue zeroing, timestamp, state writes, error
    #    copy, clear, epilogues) is the original bytes, untouched.
    Hunk(
        name="tier1_ontick_micro",
        va=0x1403ECA4E,
        old=bytes.fromhex("8d5007 488d4c2420 e86582d9ff 448b442428 49ffc0 488d155abf8400 488b7c2420 488bcf e809276600 90 4c8d442430 488d542420 488bcb e8f677e5ff 0fb6e8 4885ff 740d 488bcf e8ee806700 4c89742428"),
        new=bytes.fromhex("488d05 6fbf8400 4889442420 33ff 4c8d442430 488d542420 488bcb e81278e5ff 0fb6e8 e929000000") + b"\xcc" * 41,
        description="Tier-1 (perf): micro onTick borrowed literal name - no reserve/memcpy/free per tick",
        context=(
            (0x1403ECA06, bytes.fromhex("4439b350030000")),      # cmp r14d,[rbx+0x350] state gate
            (0x1403ECA9F, bytes.fromhex("488d4c2430")),          # join: lea rcx,[rsp+0x30] queue clear
            (0x1403ECAAE, bytes.fromhex("c7835003000002000000")),  # movl $2,0x350(%rbx) false path
        ),
    ),
    Hunk(
        name="tier1_ontick_scene",
        va=0x140390693,
        old=bytes.fromhex("418d5607 488d4dc8 e82046dfff 448b45d0 49ffc0 488d1516838a00 488b7dc8 488bcf e8c6ea6b00 90 4c8d45e8 488d55c8 488bcb e8b53bebff 0fb6f0 4885ff 740c 488bcf e8ad446d00 4c8975d0"),
        new=bytes.fromhex("488d05 2a838a00 488945c8 33ff 4c8d45e8 488d55c8 488bcb e8d03bebff 0fb6f0 e927000000") + b"\xcc" * 39,
        description="Tier-1 (perf): scene/component onTick borrowed literal name - no reserve/memcpy/free per tick",
        context=(
            (0x14039064D, bytes.fromhex("44394168")),       # cmp r8d,[rcx+0x68] state gate
            (0x1403906DF, bytes.fromhex("4084f6")),         # join: test sil,sil
            (0x1403906E4, bytes.fromhex("c7436802000000")),  # movl $2,0x68(%rbx) false path
        ),
    ),
    Hunk(
        name="tier1_ontick_playlist",
        va=0x1405FF055,
        old=bytes.fromhex("8d5607 488d4db7 e85f5cb8ff 448b45bf 49ffc0 488d1555996300 488b7db7 488bcf e805014500 90 4c8d45c7 488d55b7 488bcb e8f451c4ff 0fb6f0 4885ff 740e 488bcf e8ec5a4600 33c0 488945bf"),
        new=bytes.fromhex("488d05 68996300 488945b7 33ff 4c8d45c7 488d55b7 488bcb e80e52c4ff 0fb6f0 e928000000") + b"\xcc" * 40,
        description="Tier-1 (perf): playlist onTick borrowed literal name - no reserve/memcpy/free per tick",
        context=(
            (0x1405FF011, bytes.fromhex("397178")),         # cmp esi,[rcx+0x78] state gate
            (0x1405FF0A2, bytes.fromhex("4084f6")),         # join: test sil,sil
            (0x1405FF0A7, bytes.fromhex("c7437802000000")),  # movl $2,0x78(%rbx) false path
        ),
    ),
    Hunk(
        name="tier1_onrender",
        va=0x14039B90B,
        old=bytes.fromhex("418d5709 488d4dd0 e8a893deff 448b45d8 49ffc0 488d15e24e8a00 488b4dd0 e851386b00 90 4c8d45e0 488d55d0 488d8b48010000 e83c89eaff 440fb6f0 4c397dd0 740d 488b4dd0 e831926c00 4c897dd8 e82018deff 488d45d0 48894520 4c897dd0 48c745d808000000 ba09000000 488d4dd0 e83e93deff 448b45d8 49ffc0 488d15784e8a00 488b4dd0 e8e7376b00 90 488b4dd0 4885c9 7405 e8e0916c00"),
        new=bytes.fromhex("488d05 f64e8a00 488945d0 4c8d45e0 488d55d0 488d8b48010000 e85689eaff 440fb6f0 e975000000") + b"\xcc" * 117,
        description="Tier-1 (perf): onRender borrowed literal name; also deletes the dead second name rebuild + dead QPC",
        context=(
            (0x14039B8F6, bytes.fromhex("8983b8010000")),     # mov eax,[rbx+0x1b8] timestamp store
            (0x14039B9A8, bytes.fromhex("4584f6")),          # join: test r14b,r14b
            (0x14039B9AD, bytes.fromhex("c783b001000005000000")),  # movl $5,0x1b0(%rbx) false path
        ),
    ),
    Hunk(
        name="tier1_ondraw",
        va=0x1407AEB84,
        old=bytes.fromhex("8d5007 488d4c2468 e82f619dff 448b442470 49ffc0 488d152c9e4800 488b742468 488bce e8d3052a00 90 4c8d4598 488d542468 488bcb e8c156a9ff 440fb6f0 4885f6 740f 488bce e8b85f2b00 33c0 4889442470"),
        new=bytes.fromhex("488d05 419e4800 4889442468 33f6 4c8d4598 488d542468 488bcb e8dd56a9ff 440fb6f0 e92b000000") + b"\xcc" * 43,
        description="Tier-1 (perf): onDraw borrowed literal name - no reserve/memcpy/free per invocation",
        context=(
            (0x1407AEB42, bytes.fromhex("83bb5003000000")),  # cmpl $0,0x350(%rbx) gate
            (0x1407AEBD7, bytes.fromhex("488d4d98")),        # join: lea rcx,[rbp-0x68] queue clear
            (0x1407AEBEB, bytes.fromhex("4489b350030000")),  # mov r14d,[rbx+0x350] false path
        ),
    ),
    # 14)+15) Bullet profiler off (PROGRESS-B: always-on bt_profiler pairs per
    #    substep; accumulated node times have no reader anywhere in the game -
    #    the on-screen [G]/GENERAL sections use the game's own timestamp
    #    rings, not btProfiler nodes). Both are void functions called only
    #    for instrumentation (40 + 20 E8 callers in this build, plus tail
    #    jmps), so an immediate ret at each entry is a semantic no-op for
    #    the simulation - same physics, no TLS/list-walk/QPC per block.
    #    Saving is small (microseconds per substep); shipped as a free,
    #    zero-quality-change win, not as the lag fix.
    Hunk(
        name="bullet_profiler_begin_off",
        va=0x14016B700,
        old=bytes.fromhex("48895c2408"),
        new=bytes.fromhex("c390909090"),
        description="Bullet profiler begin_block -> ret (no reader of its stats; removes per-substep TLS/list-walk/QPC)",
        context=(
            (0x14016B705, bytes.fromhex("4889742418")),  # next insn (now unreachable, verify-only anchor)
        ),
    ),
    Hunk(
        name="bullet_profiler_end_off",
        va=0x14016B620,
        old=bytes.fromhex("4883ec28"),
        new=bytes.fromhex("c3909090"),
        description="Bullet profiler end_block -> ret (pair of begin_off; depth stack is only touched by these two)",
        context=(
            (0x14016B624, bytes.fromhex("65488b04255800")),  # mov rax,gs:0x58 TLS load (verify-only anchor)
        ),
    ),
    # 16)-18) Substep cap 1000 -> 4 at all stepSimulation call sites in this
    #    build (mov r8d,0x3e8 before call *0x60(%rax); main update_thread_task
    #    + two physics-wrapper sites). Steady state runs 1-3 substeps/call so
    #    this only bounds hitch catch-up: Bullet discards backlog past the cap
    #    (slow-motion for a tick) instead of running up to 1000 full world
    #    steps in one call and spiralling. Slightly worse temporal fidelity
    #    only in the overloaded case it engages.
    Hunk(
        name="substep_cap_main",
        va=0x140646943,
        old=bytes.fromhex("41b8e8030000"),
        new=bytes.fromhex("41b804000000"),
        description="Physics substep cap 1000 -> 4 (main update_thread_task) - anti-spiral, steady state unchanged",
        context=(
            (0x140646949, bytes.fromhex("0f5ad8")),        # cvtps2pd xmm0,xmm3 (fixed dt)
            (0x140646950, bytes.fromhex("0f5ac9 488b01 ff5060")),  # cvtps2pd xmm1; mov rax,[rcx]; call *0x60(%rax)
        ),
    ),
    Hunk(
        name="substep_cap_wrapper_a",
        va=0x140656B21,
        old=bytes.fromhex("41b8e8030000"),
        new=bytes.fromhex("41b804000000"),
        description="Physics substep cap 1000 -> 4 (physics wrapper site A)",
        context=(
            (0x140656B19, bytes.fromhex("f20f101df72f6200")),  # movsd xmm3,[fixed const]
            (0x140656B27, bytes.fromhex("f20f100d79306200")),  # movsd xmm1,[timeStep const]
        ),
    ),
    Hunk(
        name="substep_cap_wrapper_b",
        va=0x1408EAF6B,
        old=bytes.fromhex("41b8e8030000"),
        new=bytes.fromhex("41b804000000"),
        description="Physics substep cap 1000 -> 4 (physics wrapper site B)",
        context=(
            (0x1408EAF64, bytes.fromhex("488b8f48560b00")),  # mov rcx,[rdi+0xb5648] (world ptr)
            (0x1408EAF71, bytes.fromhex("f20f101d9feb3800")),  # movsd xmm3,[fixed const]
        ),
    ),
    # 19) Wrapper fixed timestep 1/180 -> 1/60 (the .rdata double at
    #    0x140c79b18 is referenced only by the two wrapper sites above):
    #    those paths go from 3 substeps per call to 1, at 60 Hz integration
    #    instead of 180 Hz (Bullet's conventional default). The main
    #    update_thread_task path uses its own adaptive divisor and is
    #    unaffected.
    Hunk(
        name="wrapper_fixed_dt_60hz",
        va=0x140C79B18,
        old=bytes.fromhex("000000206cc1763f"),
        new=bytes.fromhex("000000201111913f"),
        description="Physics wrapper fixed dt 1/180 -> 1/60 (3 substeps/call -> 1 on wrapper paths only)",
        context=(
            (0x140C79BA8, bytes.fromhex("000000201111913f")),  # timeStep const, unchanged (now == fixed)
        ),
    ),
    # 20)-22) Adaptive physics divisor forced to 60 (accepted trade-off).
    #    The serializer state machine (holder in r12, verified in this build
    #    at 0x1407a674a-0x1407a67cb) rewrites holder+0xca0 among 180/120/60.0f
    #    by segment-average thresholds, then copies it to the physics task
    #    (movss [task+0xb8] @0x1407a67e0). In heavy mode that means up to
    #    3 substeps per 1/60 call at 180 Hz integration. Patching the ctor
    #    default (180.0f) and both non-60 state writes (180.0f, 120.0f) to
    #    60.0f makes every reachable value 60.0f (the third write already
    #    is): fixed dt becomes 1/60, exactly 1 substep per call - the
    #    conventional Bullet rate, at coarser integration than 180 Hz.
    #    Verified complete: these + ctor are the only imm32 stores to
    #    holder+0xca0 in the build (SIB and rdi encodings enumerated).
    Hunk(
        name="divisor_ctor_60",
        va=0x1407A1BF2,
        old=bytes.fromhex("00003443"),
        new=bytes.fromhex("00007042"),
        description="Adaptive physics divisor ctor default 180.0f -> 60.0f (forces 1 substep/call in heavy mode)",
        context=(
            (0x1407A1BE6, bytes.fromhex("89b7980c0000")),       # mov [rdi+0xc98],esi (before)
            (0x1407A1BF6, bytes.fromhex("c787a40c000008070000")),  # movl $1800,[rdi+0xca4] countdown ctor (after)
        ),
    ),
    Hunk(
        name="divisor_write180_60",
        va=0x1407A67A7,
        old=bytes.fromhex("00003443"),
        new=bytes.fromhex("00007042"),
        description="Adaptive physics divisor state write 180.0f -> 60.0f (serializer state machine, branch B)",
        context=(
            (0x1407A6798, bytes.fromhex("66440f2ff1")),  # comisd %xmm1,%xmm14 (threshold check before)
            (0x1407A67AB, bytes.fromhex("eb1e")),          # jmp reload/copy after
        ),
    ),
    Hunk(
        name="divisor_write120_60",
        va=0x1407A67C7,
        old=bytes.fromhex("0000f042"),
        new=bytes.fromhex("00007042"),
        description="Adaptive physics divisor state write 120.0f -> 60.0f (serializer state machine, branch A)",
        context=(
            (0x1407A67B8, bytes.fromhex("66440f2ff1")),  # comisd %xmm1,%xmm14 (threshold check before)
            (0x1407A67CB, bytes.fromhex("f3410f108424")),  # movss xmm0,[r12+0xca0] reload (after)
        ),
    ),
    # 23) Solver iteration cap 10 -> 7 (accepted slightly-worse-physics
    #    trade-off; raised from 5 on 2026-12-09 after save2 measurements
    #    showed 5->7 (and even 10) cost ~nothing in the parked-plane
    #    scene once the phys_scan_* hunks landed).
    #    btSequentialImpulseConstraintSolver::solveGroupCacheFriendlyIterations
    #    (0x140136630, solver vtable 0x140ba69d8 slot11) computed its loop
    #    limit as max([this+0x128] per-manifold override max,
    #    solverInfo.m_numIterations=[rbp+0x28], ctor default 10 at
    #    world+0xd0 via solverInfo ctor 0x14013ab70). The replacement loads
    #    m_numIterations, clamps it to at most 7, and skips the clamp mov
    #    when already <=7 - so configured lower values are respected, while
    #    the default 10 (and any override max) is capped at 7. The existing
    #    per-iteration tolerance early-out is untouched.
    Hunk(
        name="solver_iterations_cap7",
        va=0x1401366B4,
        old=bytes.fromhex("8bbe28010000 3b7d28 0f4e7d28"),
        new=bytes.fromhex("8b7d28 83ff07 7e05 bf07000000"),
        description="Physics solver iterations capped at 7 (was max(override,10)) - cheaper step, slightly softer joints",
        context=(
            (0x1401366B1, bytes.fromhex("ff5038")),        # call *0x38(%rax) (setup call just before)
            (0x1401366C1, bytes.fromhex("33db85ff")),      # xor ebx,ebx; test edi,edi (loop entry after)
            (0x140136732, bytes.fromhex("3bdf7c9a")),      # loop back-edge: cmp ebx,edi; jl head
        ),
    ),
    # 24) solverInfo default iterations 10 -> 7 (covers the second,
    #    non-cache-friendly iteration loop at ~0x140136580 which reads
    #    solverInfo+0x28 directly, and the setup fallback). solverInfo ctor
    #    0x14013ab70 stores $10 at +0x28; called once with world+0xa8, so
    #    the field lives at world+0xd0 and nothing in the creation chain
    #    overwrites it afterwards (verified by subagent census).
    Hunk(
        name="solver_iterations_default7",
        va=0x14013AB76,
        old=bytes.fromhex("0a"),
        new=bytes.fromhex("07"),
        description="SolverInfo default iterations 10 -> 7 (covers non-cache-friendly loop reading solverInfo directly)",
        context=(
            (0x14013AB70, bytes.fromhex("4533c0")),        # xor r8d,r8d (before)
            (0x14013AB7A, bytes.fromhex("48b83333")),      # movabs (after)
        ),
    ),
    # 25)+26) integrateTransforms: skip already-sleeping bodies (same
    #    quality). Every other per-body loop skips act==2 (ISLAND_SLEEPING);
    #    this one only tested flags&3, so sleeping bodies (velocity already
    #    zeroed on sleep entry, gravity already skipped for them) paid two
    #    transcendentals + position integration per substep for an identity
    #    result. The original flags test at 0x14013e7cb is preserved: the
    #    trampoline replaces its jne+movaps with a jmp to a cave that first
    #    consumes the live flags (jne -> skip), then cmp act==2/je -> skip,
    #    else jmp back to the movaps. Cave is the dead int3/nopw pad at
    #    0x140a4f816 (16B int3 + 10B nopw gap after a ret, next fn at
    #    0x140a4f830; relocated 2026-12-09 from 0x140a8bb12, which
    #    lookup_len_cave now owns -- the shared address made the two
    #    caves mutually exclusive/corrupting when both were applied).
    Hunk(
        name="integrate_skip_sleeping_tramp",
        disabled=True,
        va=0x14013E7D2,
        old=bytes.fromhex("7531 0f28ce"),
        new=bytes.fromhex("e93f109100"),
        description="integrateTransforms: sleeping-body skip trampoline (flags check preserved at original site)",
        context=(
            (0x14013E7CB, bytes.fromhex("f683a001000003")),  # testb $3,[rbx+0x1a0] (kept, flags feed cave jne)
            (0x14013E7D4, bytes.fromhex("0f28ce488bcb")),    # movaps xmm1,xmm6 + mov rcx,rbx (resume target after cave; movaps must re-run: integrate callee clobbers xmm1)
        ),
    ),
    Hunk(
        name="integrate_skip_sleeping_cave",
        disabled=True,
        va=0x140A4F816,
        old=b"\xcc" * 16 + bytes.fromhex("66660f1f84000000"),
        new=bytes.fromhex("0f85e9ef6eff 80bbb001000002 0f84e05d0300 e9cd330000"),
        description="integrateTransforms cave: flags-jne skip / act==2 je cave2 (world-transform check) / jmp back to integrate path",
        context=(
            (0x140A4F80E, bytes.fromhex("0f9fc04883c428c3")),  # setbe al; epilogue ret (preceding fn end)
            (0x140A4F82E, bytes.fromhex("00004983f810723b")),  # pad tail 00 00 + next fn head (untouched)
        ),
    ),
    # Cave2 (2026-12-09): the plain act==2 skip despawned editor-spawned
    # vehicles -- bodies are added to the world already act==2, and their
    # world transform (origin doubles at body+0xf0, written by the
    # integrate call at 0x14013e800 from body+0x70) is still zero until
    # the first integration; skipping that first integration syncs the
    # vehicle at the origin and cleanup despawns it. Cave2 runs the
    # integration whenever the world-origin x qword is still exactly
    # 0.0, and skips only bodies a previous integration has placed.
    Hunk(
        name="integrate_skip_worldx_cave2",
        disabled=True,
        va=0x140A85609,
        old=b"\xcc" * 13 + bytes.fromhex("66660f1f8400"),
        new=bytes.fromhex("4883bbf000000000 0f84e4d5fcff e9e9916bff"),
        description="integrateTransforms cave2: cmp world-origin x ([rbx+0xf0]),0; je integrate (never integrated yet) / jmp skip",
        context=(
            (0x140A85601, bytes.fromhex("784883c450415ec3")),  # preceding fn epilogue ret
            (0x140A8561C, bytes.fromhex("000000004883ec08")),  # pad tail + next fn head (untouched)
        ),
    ),
    # movaps stub (2026-12-09): the trampoline overwrites the stock
    # `movaps xmm1,xmm6` at 0x14013e7d4, and both cave fallbacks must
    # re-execute it (the integrate callees clobber xmm1; without the
    # reload active bodies integrate with garbage dt). Cave1's jmp-back
    # and cave2's je-integrate land here; jmp back to 0x14013e7d7.
    # (An earlier revision jumped straight to 0xe7d4 -- mid-trampoline --
    # and hung the physics thread; do not "simplify" this.)
    Hunk(
        name="integrate_skip_movaps_stub",
        disabled=True,
        va=0x140A52BFB,
        old=b"\xcc" * 8,
        new=bytes.fromhex("0f28ce e9d4bb6eff"),
        description="integrateTransforms movaps stub: movaps xmm1,xmm6 / jmp 0x14013e7d7 (shared cave fallback)",
        context=(
            (0x140A52BF3, bytes.fromhex("24484883c4305fc3")),  # preceding fn epilogue ret
            (0x140A52C03, bytes.fromhex("cccccc66660f1f84")),  # pad remainder (untouched)
        ),
    ),
    # Physics-thread hot scan (fn 0x14064fe10, sampled ~50% of physics
    # thread PCs): per outer object it scans a ptr ring (entries
    # [rbx+0x118], cap [rbx+0x120], head [rbx+0x124], count [rbx+0x128])
    # testing entry+8/+0x10 against a target owner; found -> skip object,
    # not found -> process pair. The loop has no side effects besides the
    # found flag, so exiting on first match is semantics-identical.
    Hunk(
        name="phys_scan_early_out",
        va=0x14064FFB7,
        old=bytes.fromhex("41b101 ffc1 4983e801"),
        new=bytes.fromhex("41b101 e903000000 90"),
        description="hot ring scan: exit on first match (mov r9b,1; jmp test-found) instead of scanning full ring",
        context=(
            (0x14064FFAF, bytes.fromhex("74064c396a107503")),  # je found / cmp [rdx+0x10],r13 / jne next
            (0x14064FFC0, bytes.fromhex("75de4584c9")),          # jne loop / test r9b (untouched)
        ),
    ),
    # Same loop's div: idx=(head+iter)%cap via div r10d. Mask form via
    # trampoline cave (in-place mask encoding needs 8B, only 7B free).
    # Identical iff cap is a power of two (ring8 grower doubles from 32;
    # falls back to wrong slots but in-bounds if not -- validate in-game).
    Hunk(
        name="phys_scan_div_tramp",
        va=0x14064FFA0,
        old=bytes.fromhex("33d2 8bc1 41f7f2"),
        new=bytes.fromhex("e9e82f4000 9090"),
        description="hot ring scan: div r10d -> jmp mask cave (mov eax,ecx; lea edx,[r10-1]; and edx,eax)",
        context=(
            (0x14064FF98, bytes.fromhex("448bc00f1f440000")),  # mov r8d,eax / nop5 (loop head pad)
            (0x14064FFA7, bytes.fromhex("498b14d34c396a08")),  # mov rdx,[r11+rdx*8] / cmp [rdx+8],r13
        ),
    ),
    Hunk(
        name="phys_scan_div_cave",
        va=0x140A52F8D,
        old=b"\xcc" * 9 + bytes.fromhex("66660f1f"),
        new=bytes.fromhex("8bc1 418d52ff 21c2 e90dd0bfff"),
        description="hot ring scan mask cave: idx=(head+iter)&(cap-1), jmp back to 0x14064ffa7",
        context=(
            (0x140A52F85, bytes.fromhex("24384883c4205fc3")),  # preceding fn epilogue ret
            (0x140A52F9A, bytes.fromhex("8400000000004883")),  # pad tail + next fn head (untouched)
        ),
    ),
    # MP-44 (plan_multiplayer.md): auth-ticket fetch polls a flag that
    # only Steam callback dispatch sets, but never pumps callbacks --
    # every client connect burns the full 5 s and sends an empty
    # ticket (dedicated server64 then rejects reason-9). Pump
    # RunCallbacks inside the poll loop: trampoline at the Sleep(10)
    # setup (0x14029ccd7) into a cave that calls RunCallbacks, reloads
    # ecx=10, and jumps to the Sleep call. Cave reuses the a52bfb gap
    # (integrate movaps stub is disabled; applying both pattern-refuses).
    Hunk(
        name="steam_ticket_pump_tramp",
        va=0x14029CCD7,
        old=bytes.fromhex("b90a000000"),
        new=bytes.fromhex("e91f5f7b00"),
        description="auth ticket poll: jmp RunCallbacks cave (was mov ecx,10 for Sleep)",
        context=(
            (0x14029CCD0, bytes.fromhex("807c2448007514")),  # cmpb $0,0x48(%rsp) / jne exit
            (0x14029CCDC, bytes.fromhex("ff15deb48a00")),    # call *Sleep IAT (after)
        ),
    ),
    Hunk(
        name="steam_ticket_pump_cave",
        va=0x140A52BFB,
        old=b"\xcc" * 11 + bytes.fromhex("66660f1f84"),
        new=bytes.fromhex("ff15d75e0f00 b90a000000 e9d1a084ff"),
        description="ticket pump cave: call SteamAPI_RunCallbacks; mov ecx,10; jmp Sleep call",
        context=(
            (0x140A52BF3, bytes.fromhex("24484883c4305fc3")),  # preceding fn epilogue ret
            (0x140A52C0B, bytes.fromhex("000000000048894c")),  # pad tail + next fn head (untouched)
        ),
    ),
    # ATTEMPTED 2026-12-10: hangs world load ("Spawning…" forever, main
    #    thread re-entering ensure continuously) -- the phase-2 caller
    #    loop in 0x1405e92a0 apparently depends on the append side-effect
    #    (likely a ring-count loop condition), so skipping append+notify
    #    on found never lets the burst terminate. Do NOT enable until
    #    that loop's termination condition is read; a caller-side skip
    #    using the presence scan the caller already computes is the
    #    safer shape. Hunks kept (disabled) as the verified encoding.
    # Arctic-airport MP lag fix F1 (plan_attic_fix.md §3.1/§6): the
    # ensure-holder helper (0x1405d8bb0) appends the holder to the
    # entry+0x58 active ring and notifies every peer on EVERY call,
    # hit or miss. Phase-2 bursts (25 cells, re-fired every >550 m
    # move) multiply duplicate ring entries + add_tile events without
    # bound while a player loiters in range. Dedup: scan the ring for
    # the holder pointer first; append+notify only if absent (subtype
    # [holder+4]=1 is still set on the found path; phase-1 unload
    # erases from the ring, so re-ensure after unload re-appends).
    # Trampoline at the common tail (0x1405d8caf) into a 5-chunk chained
    # cave scan (no single padding gap fits the ~62 B scan). Chunks A/B
    # deliberately reuse the integrate-skip cave gaps (0xa4f816 /
    # 0xa85609): those hunks are disabled, and applying both sets would
    # pattern-refuse on the shared bytes -- do not enable both.
    Hunk(
        name="tile_ensure_dedup_tramp",
        disabled=True,
        va=0x1405D8CAF,
        old=bytes.fromhex("8b4f68 448b4760"),
        new=bytes.fromhex("e9626b4700 9090"),
        description="tile ensure: jmp dedup scan cave (was reload count/cap for unconditional append)",
        context=(
            (0x1405D8CA7, bytes.fromhex("85c0 0f84b5000000")),  # test rax,rax / je exit (before)
            (0x1405D8CB6, bytes.fromhex("4c897c2430 413bc8")),  # mov [rsp+0x30],r15 / cmp r8d,ecx (after)
        ),
    ),
    Hunk(
        name="tile_ensure_dedup_cave_a",
        disabled=True,
        va=0x140A4F816,
        old=b"\xcc" * 16 + bytes.fromhex("66660f1f8400000000"),
        new=bytes.fromhex("448b5768 4585d2 4489d1 448b4760 0f84dfc20300 e9da5d0300"),
        description="dedup scan A: r10d=count, test, ecx=count, r8d=cap (both preset for NF tail), je notfound, jmp B",
        context=(
            (0x140A4F80E, bytes.fromhex("0f9fc04883c428c3")),  # preceding fn epilogue ret
            (0x140A4F82F, bytes.fromhex("004983f810723b0f")),  # pad tail 00 + next fn head (untouched)
        ),
    ),
    Hunk(
        name="tile_ensure_dedup_cave_b",
        disabled=True,
        va=0x140A85609,
        old=b"\xcc" * 13 + bytes.fromhex("66660f1f8400000000"),
        new=bytes.fromhex("488b4758 8b5764 4c3b34d0 0f84e2640000 e97c120000"),
        description="dedup scan B: rax=[entry+0x58] entries, edx=head; loop cmp [rax+rdx*8],r14 / je found / jmp C (r8d=cap from A)",
        context=(
            (0x140A85601, bytes.fromhex("784883c450415ec3")),  # preceding fn epilogue ret
            (0x140A8561F, bytes.fromhex("004883ec080fae1c")),  # pad tail 00 + next fn head (untouched)
        ),
    ),
    Hunk(
        name="tile_ensure_dedup_cave_c",
        disabled=True,
        va=0x140A8689B,
        old=b"\xcc" * 11 + bytes.fromhex("66660f1f84"),
        new=bytes.fromhex("45ffca 0f8465520000 ffc2 e990530000"),
        description="dedup scan C: dec remaining / je notfound / inc idx / jmp D",
        context=(
            (0x140A86893, bytes.fromhex("484883c420415ec3")),  # preceding fn epilogue ret
            (0x140A868AB, bytes.fromhex("00000000004883ec")),  # pad tail + next fn head (untouched)
        ),
    ),
    Hunk(
        name="tile_ensure_dedup_cave_d",
        disabled=True,
        va=0x140A8BC3B,
        old=b"\xcc" * 11 + bytes.fromhex("66660f1f84"),
        new=bytes.fromhex("4439c2 0f82c599ffff 33d2 e9be99ffff"),
        description="dedup scan D: cmp idx,cap / jb loop B / xor idx / jmp B",
        context=(
            (0x140A8BC33, bytes.fromhex("09e860abffffebc3")),  # preceding fn tail ret
            (0x140A8BC4B, bytes.fromhex("0000000000488911")),  # pad tail + next fn head (untouched)
        ),
    ),
    Hunk(
        name="tile_ensure_dedup_cave_e",
        disabled=True,
        va=0x140A8BAFC,
        old=b"\xcc" * 10 + bytes.fromhex("66660f1f84000000"),
        new=bytes.fromhex("41c7460401000000 e956d2b4ff e9a8d1b4ff"),
        description="dedup scan E: found -> [holder+4]=1, jmp epilogue 0x1405d8d5f; notfound -> jmp 0x1405d8cb6 append tail (past trampoline; ecx=count/r8d=cap preset)",
        context=(
            (0x140A8BAF4, bytes.fromhex("4881c488000000c3")),  # preceding fn epilogue ret
            (0x140A8BB0E, bytes.fromhex("0000ffe0")),  # pad tail + jmp *%rax thunk (4B: lookup_len_cave follows at +0x12)
        ),
    ),
    # 27) Deactivation timer 2.0s -> 0.25s (accepted trade-off; feeds #25
    #    more sleeping bodies sooner). The load at 0x14013cb9c is redirected
    #    to an existing 0.25 double constant (0x140b72f10); the shared 2.0
    #    literal itself is untouched. Bodies below their velocity thresholds
    #    for ~15 substeps now sleep instead of 2 s; moving bodies unaffected.
    Hunk(
        name="sleep_timer_025",
        disabled=True,
        va=0x14013CB9C,
        old=bytes.fromhex("f20f10253cd3b300"),
        new=bytes.fromhex("f20f10256c63a300"),
        description="Body deactivation timer 2.0s -> 0.25s (islands sleep sooner; wake paths untouched)",
        context=(
            (0x14013CB94, bytes.fromhex("440fb6157139c800")),  # movzbl r10d,[global wake flag] (before)
            (0x14013CBB0, bytes.fromhex("488b83d0010000")),    # mov rax,[rbx+0x1d0] (after, past nop pad)
        ),
    ),
    # 28)-30) Retain the CCD manifold pointer buffer across substeps
    #    (same quality): the per-substep cleanup released manifolds (kept),
    #    then freed the pointer array and zeroed ptr+size+capacity, forcing
    #    malloc/grow every substep whenever CCD casts ran. Now: skip the
    #    free (and its alloc-counter increment), keep the pointer, and zero
    #    only the size. The destructor still frees the retained buffer.
    Hunk(
        name="manifold_buffer_keep_free",
        disabled=True,
        va=0x14013DF88,
        old=bytes.fromhex("ff05e225c800 ff15dc57c500"),
        new=b"\x90" * 12,
        description="CCD manifold buffer: skip per-substep free (buffer retained and reused)",
        context=(
            (0x14013DF86, bytes.fromhex("740c")),          # je +0xc over the free (before)
            (0x14013DF94, bytes.fromhex("c6835802000001")),  # movb $1,[rbx+0x258] (after)
        ),
    ),
    Hunk(
        name="manifold_buffer_keep_ptr",
        disabled=True,
        va=0x14013DF9B,
        old=bytes.fromhex("48c78350020000 00000000"),
        new=b"\x90" * 11,
        description="CCD manifold buffer: keep pointer (was nulled with the free)",
        context=(
            (0x14013DF94, bytes.fromhex("c6835802000001")),  # movb $1,[rbx+0x258] (before)
        ),
    ),
    Hunk(
        name="manifold_buffer_keep_cap",
        disabled=True,
        va=0x14013DFA6,
        old=bytes.fromhex("48c78344020000 00000000"),
        new=bytes.fromhex("c78344020000 00000000 90"),
        description="CCD manifold buffer: zero size only, keep capacity (append reuses allocation)",
        context=(
            (0x14013DF94, bytes.fromhex("c6835802000001")),  # movb $1,[rbx+0x258] (before, shared anchor)
            (0x14013DFBB, bytes.fromhex("4883c430")),          # add rsp,0x30 (epilogue, after)
        ),
    ),
    # 31)+32) Hook limit 1000ms -> 30000ms. The stock 1s limit is exceeded
    #    legitimately by default mission scripts during spawn on slower
    #    machines (observed: default_railroad_signals aborting at line 41,
    #    script dead, spawning broken). 30s of headroom lets defaults
    #    complete while still bounding a truly runaway callback. The micro
    #    hook (already aborting at 1000ms in stock) is untouched.
    # 33) synchronizeMotionStates: also skip act==3 (WANTS_DEACTIVATION)
    #    bodies (experimental, accepted trade-off). Path B already skipped
    #    act==2 (sleeping) and act==5 (disabled simulation); act==3 bodies
    #    are below sleep thresholds, so one substep of stale motionState is
    #    sub-centimetre - but in mixed islands act==3 can persist while the
    #    island moves, which would rubber-band. Revert with --only if so.
    Hunk(
        name="sync_skip_act3",
        disabled=True,
        va=0x14013C128,
        old=bytes.fromhex("05"),
        new=bytes.fromhex("03"),
        description="syncMotionStates: skip act==3 (wants-deactivation) bodies too - experimental, revert if rubber-banding",
        context=(
            (0x14013C11B, bytes.fromhex("8b82b0010000")),  # mov eax,[rdx+0x1b0] (before)
            (0x14013C121, bytes.fromhex("83f802")),        # cmp eax,2 (sleeping skip, kept)
            (0x14013C129, bytes.fromhex("7408")),          # je skip (after)
        ),
    ),
    # 34)+35) Case-insensitive definition lookup early length exit
    #    (workbench/load speedup, from subagent audit; verified here).
    #    find_definition_case_insensitive 0x1404d1310 copied+lowercased BOTH
    #    the entry name and the sought name (2 allocs/copies/lowercases/frees)
    #    per ring entry, only then comparing lengths. Most entries differ in
    #    length, making all of that waste. Trampoline at the entry-reserve
    #    setup: cmp entry len (edx) vs sought len ([rsi+8]); mismatch jumps
    #    straight to the loop's next-iteration tail (0x1404d14a9, which
    #    restores count/rsi/r8 from stack homes - no temps were allocated
    #    yet on this iteration, so nothing to free). Equal-length entries
    #    run the displaced inc/lea/reserve verbatim in the cave and rejoin.
    #    Cave owns the dead pad at 0x140a8bb12 (integrate cave relocated
    #    to 0x140a4f816 so both can coexist; they formerly shared it).
    Hunk(
        name="lookup_len_tramp",
        va=0x1404D1397,
        old=bytes.fromhex("ffc2 488d4c2438 e81d39cbff"),
        new=bytes.fromhex("e976a75b00") + b"\x90" * 7,
        description="Workbench load: case-insensitive lookup length pre-check trampoline (skip allocs on length mismatch)",
        context=(
            (0x1404D138D, bytes.fromhex("8b9390020000")),  # mov edx,[rbx+0x290] entry len (before)
            (0x1404D13A3, bytes.fromhex("448b642440")),    # mov r12d,[rsp+0x40] (resume target after cave)
        ),
    ),
    Hunk(
        name="lookup_len_cave",
        va=0x140A8BB12,
        old=b"\xcc" * 20 + bytes.fromhex("66660f1f8400"),
        new=bytes.fromhex("3b5608 0f858e59a4ff ffc2 488d4c2438 e899916fff e97758a4ff"),
        description="Workbench load cave: cmp entry/sought lengths, jne next-entry, else displaced reserve+resume",
        context=(
            (0x140A8BB10, bytes.fromhex("ffe0")),          # jmp *%rax (preceding fragment)
            (0x140A8BB30, bytes.fromhex("ff25facf0b00")),  # next fn thunk after pad (untouched)
        ),
    ),
    # 36)+37) Registry lookup early length exit (editor Load/menu-open
    #    speedup; twin of lookup_len_*). find_definition_registry
    #    0x1402b46b0 allocated/copied/lowercased BOTH entry and sought
    #    names per scanned entry (O(N^2) allocs over a folder of N files
    #    in the load-view bodies). Trampoline at the entry-len load: cave
    #    compares entry len vs sought len ([r13+8]) first; mismatch jumps
    #    to the loop miss tail (inc idx, 0x1402b4828) with nothing allocated
    #    this iteration; match runs the displaced len-store/inc/reserve
    #    setup and resumes at the reserve lea. Cave is the dead pad at
    #    0x140a8bb36 (16x cc + nopw, preceded by jmp *mem, never fallen
    #    through; ends exactly at the next fn at 0x140a8bb50).
    Hunk(
        name="registry_len_tramp",
        va=0x1402B4714,
        old=bytes.fromhex("8b96f0000000 8955d8 ffc2"),
        new=bytes.fromhex("e91d747d00") + b"\x90" * 6,
        description="Workbench load: registry lookup length pre-check trampoline (skip allocs on length mismatch)",
        context=(
            (0x1402B470C, bytes.fromhex("48c745d800000000")),  # movq $0,-0x28(%rbp) entry temp zero (before)
            (0x1402B471F, bytes.fromhex("488d4dd0")),          # lea rcx,[rbp-0x30] (resume target after cave)
        ),
    ),
    Hunk(
        name="registry_len_cave",
        va=0x140A8BB36,
        old=b"\xcc" * 16 + bytes.fromhex("66660f1f840000000000"),
        new=bytes.fromhex("8b96f0000000 413b5508 0f85e28c82ff 8955d8 ffc2 e9cf8b82ff"),
        description="Registry cave: cmp entry/sought lengths, jne miss-tail, else displaced len-store/inc/resume",
        context=(
            (0x140A8BB30, bytes.fromhex("ff25facf0b00")),  # jmp *[rip] thunk before pad (never falls through)
            (0x140A8BB50, bytes.fromhex("4883ec48")),      # next fn head sub rsp,0x48 (untouched)
        ),
    ),
    # 38)-43) Rebrand display strings Stormworks -> Physicsworks (user
    #    request). Only short display strings with >=2 pad bytes after their
    #    NUL are patched (span consumes exactly 2 pad bytes); functional
    #    path/name strings (AppData path, /Stormworks/ folder, Stormworks
    #    Logo asset name, standalone Stormworks at 0x140c61ee8, Xmas
    #    Stormworks with 0 pad) are deliberately untouched. The title logo
    #    itself is a texture (rom/graphics/ui/logo_d.txtr), not text.
    Hunk(
        name="brand_welcome",
        va=0x140C6E7D3,
        old=bytes.fromhex("53746f726d776f726b73 00 0000"),
        new=bytes.fromhex("50687973696373776f726b73 00"),
        description="Rebrand: 'Welcome to Physicsworks' loading text",
        context=(
            (0x140C6E7CB, bytes.fromhex("636f6d6520746f20")),  # "come to " (before)
            (0x140C6E7E0, bytes.fromhex("646174612f74696c")),  # "data/til" next string (after)
        ),
    ),
    Hunk(
        name="brand_shirt",
        va=0x140C0163E,
        old=bytes.fromhex("53746f726d776f726b73 00 0000"),
        new=bytes.fromhex("50687973696373776f726b73 00"),
        description="Rebrand: 'Shirt Physicsworks' merch name",
        context=(
            (0x140C01636, bytes.fromhex("0000536869727420")),  # "\0Shirt " (before)
            (0x140C0164B, bytes.fromhex("00000000003877cb")),  # pad+pointer bytes (after)
        ),
    ),
    Hunk(
        name="brand_hoodie",
        va=0x140C01AC7,
        old=bytes.fromhex("53746f726d776f726b73 00 0000"),
        new=bytes.fromhex("50687973696373776f726b73 00"),
        description="Rebrand: 'Hoodie Physicsworks' merch name",
        context=(
            (0x140C01ABF, bytes.fromhex("00486f6f64696520")),  # "\0Hoodie " (before)
            (0x140C01AD4, bytes.fromhex("000000006d657368")),  # pad + "mesh" (after)
        ),
    ),
    Hunk(
        name="brand_xmas2",
        va=0x140BFE1A5,
        old=bytes.fromhex("53746f726d776f726b732032 00 0000"),
        new=bytes.fromhex("50687973696373776f726b732032 00"),
        description="Rebrand: 'Xmas Physicsworks 2' event name",
        context=(
            (0x140BFE19D, bytes.fromhex("000000586d617320")),  # "\0\0\0Xmas " (before)
            (0x140BFE1B4, bytes.fromhex("00000000f8a1cb40")),  # pad+pointer bytes (after)
        ),
    ),
    Hunk(
        name="brand_early_access",
        va=0x140C02988,
        old=bytes.fromhex("53746f726d776f726b73204561726c7920416363657373204c61756e6368696e673a 00 0000"),
        new=bytes.fromhex("50687973696373776f726b73204561726c7920416363657373204c61756e6368696e673a 00"),
        description="Rebrand: 'Physicsworks Early Access Launching:' ore name",
        context=(
            (0x140C02980, bytes.fromhex("4f72650000000000")),  # "Ore\0..." (before)
            (0x140C029AD, bytes.fromhex("000000476f6c6420")),  # pad + "Gold " (after)
        ),
    ),
    Hunk(
        name="brand_now_released",
        va=0x140C029D8,
        old=bytes.fromhex("53746f726d776f726b73204e6f772052656c656173656421 00 0000"),
        new=bytes.fromhex("50687973696373776f726b73204e6f772052656c656173656421 00"),
        description="Rebrand: 'Physicsworks Now Released!' ingot name",
        context=(
            (0x140C029D0, bytes.fromhex("676f740000000000")),  # "got\0..." (before)
            (0x140C029F3, bytes.fromhex("000000000049726f")),  # pad + "Iro" (after)
        ),
    ),
    # 38)-40) Load-view temp2 borrow (x3 case blocks in 0x140681430).
    #    Each block built temp1 as a basename prefix copy of temp2 (the full
    #    narrow name), then copied it back into temp2 and freed temp1.
    #    Borrow instead: truncate temp2 in place (len := basename len,
    #    NUL at [basename]), skip temp1 entirely (its EH flag set/clear pair
    #    is net-zero and inside the replaced span), jump to the merge.
    #    Found-dot preserved blocks at each span end re-enter via the
    #    cmp/cmov head, falling through to the stub - verified single entry.
    Hunk(
        name="loadview_tmp_borrow",
        va=0x140681840,
        old=bytes.fromhex("4c89ade800000048c785f000000000000000488d8de8000000e8621fb0ff4183cf0444897c2460899df00000008d5301488d8de8000000e84434b0ff8bb5f0000000897540488b8de8000000c6040e00448bc3488bd7488bf9e8e2d83c008b9df40000008bd3488d4c2468e81034b0ff4c8b6c246885db740f448d4601488bd7498bcde8b8d83c00897424704183e7fb44897c24604885ff741c488bcfe8a6323e0033c948898df0000000eb0b".replace(" ", "")),
        new=bytes.fromhex("895c2470 895d40 c6041f00 4989fd 33c9 e9a3000000") + b"\x90" * 152,
        description="Workbench load list: borrow temp2 as basename (skip temp1 alloc/copy/free) - tmp case",
        context=(
            (0x14068183A, bytes.fromhex("83fbff0f44de")),  # cmp $-1,ebx; cmove ebx,esi (before)
            (0x1406818ED, bytes.fromhex("2b5c2468")),      # sub ebx,[rsp+0x68] found-dot (preserved, after)
        ),
    ),
    Hunk(
        name="loadview_backups_borrow",
        va=0x1406827B0,
        old=bytes.fromhex("4c8975a848c745b000000000488d4da8e8fb0fb0ff410fbaef0c44897c2460895db08d5301488d4da8e8e224b0ff448b75b044897548488b75a841c6043600448bc3488bd7488bcee883c93c008b5db48bd3488d4c2468e8b424b0ff4c8b6c246885db740f458d4601488bd6498bcde85cc93c004489742470410fbaf70c44897c24604885f67419488bcee848233e0033c948894db0eb0b".replace(" ", "")),
        new=bytes.fromhex("895c2470 895d48 4189de c6041f00 4989fd 33c9 e98b000000") + b"\x90" * 128,
        description="Workbench load list: borrow temp2 as basename - backups case",
        context=(
            (0x1406827AA, bytes.fromhex("83fbff0f44de")),  # cmp/cmov (before)
            (0x140682848, bytes.fromhex("2b5c2468")),      # found-dot sub (preserved, after)
        ),
    ),
    Hunk(
        name="loadview_preset_borrow",
        va=0x1406830D0,
        old=bytes.fromhex("4c89758848c7459000000000488d4d88e8db06b0ff410fbaef1544897c2460895d908d5301488d4d88e8c21bb0ff448b7590488b758841c6043600448bc3488bd7488bcee867c03c008b5d948bd3488d4c2468e8981bb0ff85db7411458d4601488bd6488b4c2468e843c03c004489742470410fbaf71544897c24604885f67419488bcee82f1a3e0033c948894d90eb0b".replace(" ", "")),
        new=bytes.fromhex("895c2470 4189de c6041f00 33c9 e98a000000") + b"\x90" * 127,
        description="Workbench load list: borrow temp2 as basename - preset case",
        context=(
            (0x1406830CA, bytes.fromhex("83fbff0f44de")),  # cmp/cmov (before)
            (0x140683161, bytes.fromhex("2b5c2468")),      # found-dot sub (preserved, after)
        ),
    ),
    # 44)+45) Loading-screen disclaimer: localized string id 114
    #    ("Welcome to Stormworks", registered at 0x1402578f6) is redirected
    #    to a disclaimer stored in trailing .rdata raw padding
    #    (0x140d88c91, 375 zero bytes to the raw section end, after the
    #    last import name whose NUL terminator is preserved). Wherever
    #    id 114's text is displayed (welcome/loading/objective), the
    #    disclaimer now reads instead.
    Hunk(
        name="disclaimer_storage",
        va=0x140D88C91,
        old=b"\x00" * 153,
        new=b"PhysicsWorks is a heavy reworking of Stormworks, With the end goal of making Stormworks a more playable and enjoyable game; By the people for the people\x00",
        description="Disclaimer storage in trailing .rdata padding (153 bytes)",
        context=(
            (0x140D88C81, bytes.fromhex("63416464726573730000000000000000")),  # "cAddress\0" + pad (before)
            (0x140D88D2A, b"\x00" * 16),  # zeros after span (after)
        ),
    ),
    Hunk(
        name="disclaimer_redirect",
        va=0x1402578F6,
        old=bytes.fromhex("4c8d05cb6ea100"),
        new=bytes.fromhex("4c8d059413b300"),
        description="Register disclaimer as localized string id 114 (was 'Welcome to Stormworks')",
        context=(
            (0x1402578F1, bytes.fromhex("e8faf1ffff")),  # call register-next (before)
            (0x1402578FD, bytes.fromhex("ba72000000")),  # mov edx,0x72 (id still 114, after)
        ),
    ),
    # 46) Loading-screen disclaimer: localized string id 0x273
    #    ("Loading...", single display site at 0x14068ce24 in loading UI
    #    construction) registered from 0x14025ac54 is redirected to the
    #    same disclaimer storage as hunk 44. The loading screen status
    #    text now reads the disclaimer instead of "Loading...".
    Hunk(
        name="disclaimer_redirect_loading",
        va=0x14025AC54,
        old=bytes.fromhex("4c8d053dda9400"),
        new=bytes.fromhex("4c8d0536e0b200"),
        description="Register disclaimer as localized string id 0x273 (loading screen status text, was 'Loading...')",
        context=(
            (0x14025AC4F, bytes.fromhex("e89cbeffff")),  # call register-next (before)
            (0x14025AC5B, bytes.fromhex("ba73020000")),  # mov edx,0x273 (after)
        ),
    ),
    # 47) Photosensitivity-screen disclaimer: localized string id 0xaa1
    #    (warning body, registered at 0x140267774 under the
    #    "PHOTOSENSITIVITY WARNING" title id 0xaa0) redirected to the same
    #    disclaimer storage as hunks 44-45. The screen shown right after
    #    the Geometa splash now reads the disclaimer as its body text.
    Hunk(
        name="disclaimer_redirect_warning",
        disabled=True,
        va=0x140267774,
        old=bytes.fromhex("4c8d05f5449a00"),
        new=bytes.fromhex("4c8d051615b200"),
        description="Register disclaimer as localized string id 0xaa1 (photosensitivity screen body, after Geometa splash)",
        context=(
            (0x14026776F, bytes.fromhex("e87cf3feff")),  # call register-next (before)
            (0x14026777B, bytes.fromhex("baa10a0000")),  # mov edx,0xaa1 (after)
        ),
    ),
    # 48) Disclaimer as the photosensitivity screen's third text element:
    #    id 0xaa2 ("IMMEDIATELY stop playing...") registration redirected
    #    to the disclaimer storage. Title + main warning paragraph (id
    #    0xaa1, restored to stock) stay intact; the disclaimer reads on
    #    that screen every startup, right after the warning. A truly
    #    separate splash page would need a new app-state stage (splash
    #    tick visibility logic) plus a ~150B cave for a fourth element -
    #    not attempted; this is the closest safe placement.
    Hunk(
        name="disclaimer_redirect_footer",
        disabled=True,
        va=0x14026778D,
        old=bytes.fromhex("4c8d054c469a00"),
        new=bytes.fromhex("4c8d05fd14b200"),
        description="Register disclaimer as localized string id 0xaa2 (photosensitivity screen footer element)",
        context=(
            (0x140267788, bytes.fromhex("e863f3feff")),  # call register-next (before)
            (0x140267794, bytes.fromhex("baa20a0000")),  # mov edx,0xaa2 (after)
        ),
    ),
    Hunk(
        name="hook_limit_component_30s",
        va=0x1403903F8,
        old=bytes.fromhex("3de8030000"),
        new=bytes.fromhex("3d30750000"),
        description="Component Lua hook limit 1000ms -> 30000ms (default mission scripts legitimately exceed 1s during spawn)",
        context=(
            (0x1403903F4, bytes.fromhex("412b4670")),  # sub eax,[r14+0x70] (elapsed, before)
            (0x1403903FD, bytes.fromhex("0f86fb010000")),  # jbe epilogue (after)
        ),
    ),
    Hunk(
        name="hook_limit_playlist_30s",
        va=0x1405FEDD8,
        old=bytes.fromhex("3de8030000"),
        new=bytes.fromhex("3d30750000"),
        description="Playlist Lua hook limit 1000ms -> 30000ms (default mission scripts legitimately exceed 1s during spawn)",
        context=(
            (0x1405FEDD1, bytes.fromhex("412b8680000000")),  # sub eax,[r14+0x80] (elapsed, before)
            (0x1405FEDDD, bytes.fromhex("0f86d8010000")),  # jbe epilogue (after)
        ),
    ),
    # Splash wordmark enlargement x2 (fn 0x140899e40, wordmark quad builder;
    # called from splash tick 0x14089a786 with rcx=&this+0x90 studio entry).
    # Quad vertices: x = imm -1.0/+1.0, y = 2*(arg*scale) - 1.6 with scale
    # consts at 0x140c796a8 (+0.0771484375) / 0x140c7a810 (-0.0771484375) —
    # rip-relative refs to both consts exist ONLY in this function (verified
    # by .text scan), so doubling the .rdata values + the x immediates
    # scales the quad uniformly 2x. UVs unchanged (same bottom strip).
    Hunk(
        name="splash_wordmark_x_neg_1",
        va=0x140899ECA,
        old=bytes.fromhex("000080bf"),
        new=bytes.fromhex("000000c0"),
        description="Splash wordmark quad x -1.0 -> -2.0 (vertex 0)",
        context=(
            (0x140899EC2, bytes.fromhex("0d79fe3d0041c706")),  # subss [1.6] + movl imm (before)
            (0x140899ECE, bytes.fromhex("f3410f114e044589")),  # movss [r14+4] (after)
        ),
    ),
    Hunk(
        name="splash_wordmark_x_neg_2",
        va=0x140899EF0,
        old=bytes.fromhex("000080bf"),
        new=bytes.fromhex("000000c0"),
        description="Splash wordmark quad x -1.0 -> -2.0 (vertex 1)",
        context=(
            (0x140899EE8, bytes.fromhex("54fe3d0041c74618")),  # subss [1.6] + movl imm,[r14+0x18] (before)
            (0x140899EF4, bytes.fromhex("f3410f11761c4589")),  # movss [r14+0x1c] (after)
        ),
    ),
    Hunk(
        name="splash_wordmark_x_pos_1",
        va=0x140899F02,
        old=bytes.fromhex("0000803f"),
        new=bytes.fromhex("00000040"),
        description="Splash wordmark quad x +1.0 -> +2.0 (vertex 2)",
        context=(
            (0x140899EFA, bytes.fromhex("45896e2041c74630")),  # mov [r14+0x20],0 + movl imm (before)
            (0x140899F06, bytes.fromhex("f3410f1176344589")),  # movss [r14+0x34] (after)
        ),
    ),
    Hunk(
        name="splash_wordmark_x_pos_2",
        va=0x140899F14,
        old=bytes.fromhex("0000803f"),
        new=bytes.fromhex("00000040"),
        description="Splash wordmark quad x +1.0 -> +2.0 (vertex 3)",
        context=(
            (0x140899F0C, bytes.fromhex("45896e3841c74648")),  # mov [r14+0x38],0 + movl imm (before)
            (0x140899F18, bytes.fromhex("f3410f114e4c4589")),  # movss [r14+0x4c] (after)
        ),
    ),
    Hunk(
        name="splash_wordmark_scale_pos",
        va=0x140C796A8,
        old=bytes.fromhex("00009e3d"),
        new=bytes.fromhex("00009e3e"),
        description="Splash wordmark quad y-scale const +0.0771484375 -> +0.154296875",
        context=(
            (0x140C796A0, bytes.fromhex("2d439c3d2db29d3d")),  # preceding floats (before)
            (0x140C796AC, bytes.fromhex("a1a0a03dc139a33d")),  # following floats (after)
        ),
    ),
    Hunk(
        name="splash_wordmark_scale_neg",
        va=0x140C7A810,
        old=bytes.fromhex("00009ebd"),
        new=bytes.fromhex("00009ebe"),
        description="Splash wordmark quad y-scale const -0.0771484375 -> -0.154296875",
        context=(
            (0x140C7A808, bytes.fromhex("9a9999bd9c9999bd")),  # preceding floats (before)
            (0x140C7A814, bytes.fromhex("0ad7a3bd7b14aebd")),  # following floats (after)
        ),
    ),
)


@dataclass(frozen=True)
class Section:
    name: str
    va: int        # RVA
    vsize: int
    rawsize: int
    rawptr: int


def parse_pe(data: bytes):
    """Return (imagebase, [Section]) for a PE32+ image, or raise PatchError."""
    if len(data) < 0x40 or data[0:2] != b"MZ":
        raise PatchError("not an MZ/PE file")
    pe = struct.unpack_from("<I", data, 0x3C)[0]
    if data[pe:pe + 4] != b"PE\0\0":
        raise PatchError("missing PE signature")
    numsec = struct.unpack_from("<H", data, pe + 6)[0]
    optsize = struct.unpack_from("<H", data, pe + 20)[0]
    opt = pe + 24
    if struct.unpack_from("<H", data, opt)[0] != 0x20B:
        raise PatchError("expected PE32+ (optional magic 0x20b)")
    imagebase = struct.unpack_from("<Q", data, opt + 24)[0]
    sections = []
    for i in range(numsec):
        off = opt + optsize + 40 * i
        name = data[off:off + 8].rstrip(b"\0").decode("ascii", "replace")
        vsize, va, rawsize, rawptr = struct.unpack_from("<IIII", data, off + 8)
        sections.append(Section(name, va, vsize, rawsize, rawptr))
    return imagebase, sections


def va_to_offset(va: int, imagebase: int, sections) -> int:
    rva = va - imagebase
    for s in sections:
        if s.va <= rva < s.va + s.rawsize:
            return s.rawptr + (rva - s.va)
    raise PatchError(f"VA {va:#x} is not in any section's raw data")


def read_at(data: bytes, va: int, length: int, imagebase: int, sections) -> bytes:
    off = va_to_offset(va, imagebase, sections)
    return data[off:off + length]


def hunk_state(data: bytes, hunk: Hunk, imagebase: int, sections) -> str:
    cur = read_at(data, hunk.va, len(hunk.old), imagebase, sections)
    if cur != hunk.old and cur != hunk.new:
        return "mismatch"
    for cva, cbytes in hunk.context:
        if read_at(data, cva, len(cbytes), imagebase, sections) != cbytes:
            return "mismatch"
    return "original" if cur == hunk.old else "patched"


def patch_status(data: bytes, hunks=HUNKS):
    """Return (overall, {hunk_name: state}); overall is unpatched|patched|mixed|mismatch|error."""
    try:
        imagebase, sections = parse_pe(data)
    except PatchError:
        return "error", {}
    states = {h.name: hunk_state(data, h, imagebase, sections) for h in hunks}
    vals = set(states.values())
    if "mismatch" in vals:
        overall = "mismatch"
    elif vals == {"original"}:
        overall = "unpatched"
    elif vals == {"patched"}:
        overall = "patched"
    else:
        overall = "mixed"
    return overall, states


def _transform(data: bytes, hunks, from_state: str, verb: str) -> bytes:
    """Move every hunk from from_state to the other state. Hunks already in the
    target state are left alone, so a partially patched exe (e.g. v1 hunks
    applied, v2 hunks not yet) can be completed/reverted incrementally.
    Any hunk in an unexpected state (mismatch) aborts the whole transform."""
    imagebase, sections = parse_pe(data)
    out = bytearray(data)
    for h in hunks:
        state = hunk_state(data, h, imagebase, sections)
        if state == from_state:
            off = va_to_offset(h.va, imagebase, sections)
            replacement = h.new if from_state == "original" else h.old
            out[off:off + len(replacement)] = replacement
        elif state not in ("original", "patched"):
            raise PatchError(f"{verb}: hunk {h.name} is {state!r} (bytes at {h.va:#x}: {read_at(data, h.va, len(h.old), imagebase, sections).hex(' ')})")
    return bytes(out)


def apply_patches(data: bytes, hunks=HUNKS) -> bytes:
    return _transform(data, hunks, "original", "apply")


def revert_patches(data: bytes, hunks=HUNKS) -> bytes:
    return _transform(data, hunks, "patched", "revert")


def sha256_hex(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def _refuse_readonly(path: Path) -> bool:
    resolved = str(path.resolve())
    return resolved == READONLY_PREFIX or resolved.startswith(READONLY_PREFIX + "/")


def _write_atomic(path: Path, payload: bytes, mode: int) -> None:
    tmp = path.with_name(path.name + ".tmp-patch")
    try:
        tmp.write_bytes(payload)
        os.chmod(tmp, mode)
        os.replace(tmp, path)
    except BaseException:
        if tmp.exists():
            tmp.unlink()
        raise


def main(argv=None, hunks=HUNKS) -> int:
    ap = argparse.ArgumentParser(description="PhysicsWorks stormworks64.exe patcher (see patches/README.md)")
    ap.add_argument("exe", help="path to stormworks64.exe")
    mode = ap.add_mutually_exclusive_group()
    mode.add_argument("--apply", action="store_true", help="apply the patch")
    mode.add_argument("--revert", action="store_true", help="remove the patch")
    ap.add_argument("--output", help="with --apply/--revert: write the result to this copy instead of modifying EXE in place")
    ap.add_argument("--only", action="append", metavar="NAME",
                    help="restrict to hunk(s) with this name (repeatable); default: all hunks")
    ap.add_argument("--allow-unknown-hash", action="store_true",
                    help="apply even if the exe SHA-256 differs from the verified build (byte patterns must still match exactly)")
    ap.add_argument("--backup-suffix", default=".pre-patch.bak", help="backup suffix for in-place apply (default .pre-patch.bak)")
    args = ap.parse_args(argv)
    if args.only:
        known = {h.name for h in hunks}
        unknown = [n for n in args.only if n not in known]
        if unknown:
            print(f"error: unknown hunk name(s): {', '.join(unknown)} (known: {', '.join(sorted(known))})", file=sys.stderr)
            return 2
        hunks = tuple(h for h in hunks if h.name in args.only)
        print(f"--only: restricting to {', '.join(h.name for h in hunks)}")
    else:
        skipped = [h.name for h in hunks if h.disabled]
        if skipped:
            print(f"skipping disabled hunks: {', '.join(skipped)} (use --only to apply them explicitly)")
        hunks = tuple(h for h in hunks if not h.disabled)

    path = Path(args.exe)
    if not path.is_file():
        print(f"error: no such file: {path}", file=sys.stderr)
        return 2
    data = path.read_bytes()
    try:
        imagebase, sections = parse_pe(data)
    except PatchError as e:
        print(f"error: {e}", file=sys.stderr)
        return 2
    overall, states = patch_status(data, hunks)
    digest = sha256_hex(data)
    print(f"exe: {path}")
    print(f"sha256: {digest}" + ("  (matches verified build)" if digest == EXPECTED_SHA256 else "  (NOT the verified build)"))
    for h in hunks:
        try:
            off = va_to_offset(h.va, imagebase, sections)
            offs = f"file offset {off:#x}"
        except PatchError:
            offs = "file offset n/a"
        print(f"  {h.name}: {states.get(h.name, 'error')}  VA {h.va:#x} ({offs})  {h.description}")

    vals = set(states.values())
    if not args.apply and not args.revert:
        bad = overall in ("mismatch", "error")
        print(f"status: {overall}" + ("  <- pattern mismatch, will not patch" if bad else ""))
        return 2 if bad else 0

    if "mismatch" in vals or "error" in vals:
        print(f"error: patch status is {overall!r} (states={states}); refusing to {'apply' if args.apply else 'revert'}", file=sys.stderr)
        return 2
    if args.apply and vals == {"patched"}:
        print("already patched; nothing to do")
        return 0
    if args.revert and vals == {"original"}:
        print("already unpatched; nothing to do")
        return 0

    # Hash guard applies to a pristine exe. On a partially patched exe the
    # exact byte patterns + contexts verified above are the guard (the hash
    # necessarily differs once any hunk is applied).
    if args.apply and vals == {"original"} and digest != EXPECTED_SHA256 and not args.allow_unknown_hash:
        print(f"error: sha256 {digest} != verified build {EXPECTED_SHA256}.\n"
              "Pass --allow-unknown-hash only if you have confirmed the byte patterns "
              "above still match your build (e.g. after a Steam update).", file=sys.stderr)
        return 3

    result = apply_patches(data, hunks) if args.apply else revert_patches(data, hunks)
    src_mode = path.stat().st_mode & 0o7777

    if args.output:
        out = Path(args.output)
        if out.resolve() == path.resolve():
            print("error: --output must differ from the exe path (in-place apply with --apply only)", file=sys.stderr)
            return 3
        _write_atomic(out, result, src_mode)
        print(f"{'patched' if args.apply else 'reverted'} copy written: {out}")
        print(f"result sha256: {sha256_hex(result)}")
        return 0

    if _refuse_readonly(path):
        print(f"error: refusing to modify anything under {READONLY_PREFIX} (read-only analysis copy, GOAL.md)", file=sys.stderr)
        return 3

    if args.apply:
        backup = path.with_name(path.name + args.backup_suffix)
        if backup.exists():
            # A pre-existing backup is only kept if it is itself a fully
            # unpatched copy (that is exactly what an earlier partial apply
            # leaves behind), so --revert can still restore the original.
            backup_overall, _ = patch_status(backup.read_bytes(), hunks)
            if backup_overall != "unpatched":
                print(f"error: backup exists but is not a clean unpatched copy (status {backup_overall!r}); "
                      f"refusing to overwrite: {backup}\nRevert first (--revert), or move/delete that backup yourself.", file=sys.stderr)
                return 3
            print(f"keeping existing backup (fully unpatched original): {backup}")
        else:
            backup.write_bytes(data)
            print(f"backup written: {backup}")
    _write_atomic(path, result, src_mode)
    print(f"{path} {'patched' if args.apply else 'reverted'} in place")
    print(f"result sha256: {sha256_hex(result)}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
