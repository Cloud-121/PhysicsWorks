#!/usr/bin/env python3
"""Tests for patches/apply_patch.py. Run: python3 -m unittest patches/test_apply_patch.py -v

Uses a tiny synthetic PE32+ image (same shape as scripts/test_progress.py),
so no game files are needed.
"""
import contextlib
import importlib.util
import io
import struct
import sys
import tempfile
import unittest
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
_spec = importlib.util.spec_from_file_location("pw_apply_patch", HERE / "apply_patch.py")
assert _spec is not None and _spec.loader is not None
patch = importlib.util.module_from_spec(_spec)
sys.modules["pw_apply_patch"] = patch
_spec.loader.exec_module(patch)

BASE = 0x140000000


def build_pe() -> bytes:
    """PE32+ with one .text section RVA 0x1000-0x4000 at file offset 0x400."""
    img = bytearray(0x3800)
    img[0:2] = b"MZ"
    struct.pack_into("<I", img, 0x3C, 0x40)
    img[0x40:0x44] = b"PE\0\0"
    coff = 0x44
    struct.pack_into("<HHIIIHH", img, coff, 0x8664, 1, 0, 0, 0, 240, 0x22)
    opt = coff + 20
    struct.pack_into("<H", img, opt, 0x20B)
    struct.pack_into("<Q", img, opt + 24, BASE)
    struct.pack_into("<I", img, opt + 56, 0x6000)
    struct.pack_into("<I", img, opt + 108, 16)
    table = opt + 240
    struct.pack_into("<8sIIIIIIHHI", img, table, b".text", 0x3000, 0x1000, 0x3000, 0x400, 0, 0, 0, 0, 0x60000020)
    return bytes(img)


def put(data: bytes, rva: int, payload: bytes) -> bytes:
    img = bytearray(data)
    off = 0x400 + (rva - 0x1000)
    img[off:off + len(payload)] = payload
    return bytes(img)


def get(data: bytes, rva: int, n: int) -> bytes:
    off = 0x400 + (rva - 0x1000)
    return data[off:off + n]


H1 = patch.Hunk("h1", BASE + 0x1010, b"\xb8\x20\x00\x00\x00", b"\xb8\x04\x00\x00\x00", "test hunk 1")
H2 = patch.Hunk("h2", BASE + 0x1020, bytes.fromhex("e837b78fff"), b"\x90" * 5, "test hunk 2",
                context=((BASE + 0x1030, bytes.fromhex("e8a0b68fff")),))
HUNKS = (H1, H2)


def synthetic() -> bytes:
    data = build_pe()
    data = put(data, 0x1010, H1.old)
    data = put(data, 0x1020, H2.old)
    data = put(data, 0x1030, H2.context[0][1])
    return data


class RealHunks(unittest.TestCase):
    def test_shape(self):
        for h in patch.HUNKS:
            self.assertEqual(len(h.old), len(h.new))
            self.assertNotEqual(h.old, h.new)
        argq = patch.HUNKS[0]
        diffs = [i for i, (a, b) in enumerate(zip(argq.old, argq.new)) if a != b]
        self.assertEqual(diffs, [5])  # the 0x20 immediate byte, and only it
        self.assertEqual((argq.old[5], argq.new[5]), (0x20, 0x04))
        aabb = patch.HUNKS[1]
        self.assertEqual(aabb.new, b"\x90" * 5)
        self.assertEqual(aabb.old[0], 0xE8)
        self.assertEqual(len(patch.EXPECTED_SHA256), 64)
        # P41 hunks: je +4 must land exactly on the jae (offset 2+4 cmp = 6),
        # cmp immediate 1->2, ja(0f87)->jae(0f83), rel32 unchanged.
        for name in ("p41_host_null_guard", "p41_client_null_guard"):
            h = next(x for x in patch.HUNKS if x.name == name)
            self.assertEqual(h.old[:2], b"\x74\x0a")
            self.assertEqual(h.new[:2], b"\x74\x04")
            self.assertEqual(h.old[2:5], h.new[2:5])
            self.assertEqual((h.old[5], h.new[5]), (1, 2))
            self.assertEqual((h.old[6], h.old[7]), (0x0F, 0x87))
            self.assertEqual((h.new[6], h.new[7]), (0x0F, 0x83))
            self.assertEqual(h.old[8:], h.new[8:])
        # Hook-abort hunks: 29-byte raise tail; both rel32s must land on the
        # verified getter (0x140183650) and raise (0x1400a01f0) in this build.
        import struct as _st
        for name, state_off in (("hook_abort_component", 0x68), ("hook_abort_playlist", 0x78)):
            h = next(x for x in patch.HUNKS if x.name == name)
            self.assertEqual(len(h.new), 29)
            self.assertEqual(h.new[:4], bytes([0x41, 0xC7, 0x46, state_off]))
            self.assertEqual(h.new[4:8], b"\x02\x00\x00\x00")
            self.assertEqual(h.new[17:20], bytes.fromhex("4889c2"))
            self.assertEqual(h.new[20:24], bytes.fromhex("498b4e08"))
            t1 = h.va + 12 + 5 + _st.unpack_from("<i", h.new, 13)[0]
            t2 = h.va + 24 + 5 + _st.unpack_from("<i", h.new, 25)[0]
            self.assertEqual(t1, 0x140183650)
            self.assertEqual(t2, 0x1400A01F0)
        # F-P12 trampoline+cave: every rel32 must land where intended.
        tramp = next(x for x in patch.HUNKS if x.name == "fp12_template_trampoline")
        cave = next(x for x in patch.HUNKS if x.name == "fp12_template_cave")
        self.assertEqual(len(tramp.new), 12)
        self.assertEqual(tramp.new[0], 0xE9)
        self.assertEqual(tramp.va + 5 + _st.unpack_from("<i", tramp.new, 1)[0], cave.va)
        self.assertEqual(tramp.new[5:], b"\x90" * 7)
        self.assertEqual(cave.old[:21], b"\xcc" * 21)
        self.assertEqual(len(cave.new), 29)
        self.assertEqual(cave.new[:6], bytes.fromhex("81fd69000000"))  # cmp ebp,105
        self.assertEqual(cave.va + 12 + _st.unpack_from("<i", cave.new, 8)[0], 0x1405A5E88)  # jae fail exit
        self.assertEqual(cave.new[12:14], bytes.fromhex("ff01"))  # displaced incl (%rcx)
        self.assertEqual(cave.va + 19 + 5 + _st.unpack_from("<i", cave.new, 20)[0], 0x1409BAB58)  # alloc
        self.assertEqual(cave.va + 24 + 5 + _st.unpack_from("<i", cave.new, 25)[0], 0x1405A5DAB)  # jmp back
        # Tier-1 hunks: borrowed-literal lea, call_named target, jmp-to-join.
        tier1 = {
            "tier1_ontick_micro": (0x140C389C4, 0x1403ECA9F, 3),
            "tier1_ontick_scene": (0x140C389C4, 0x1403906DF, 3),
            "tier1_ontick_playlist": (0x140C389C4, 0x1405FF0A2, 3),
            "tier1_onrender": (0x140C40808, 0x14039B9A8, 4),
            "tier1_ondraw": (0x140C389CC, 0x1407AEBD7, 4),
        }
        for name, (literal, join, result_len) in tier1.items():
            h = next(x for x in patch.HUNKS if x.name == name)
            self.assertEqual(h.new[:3], bytes.fromhex("488d05"), name)
            self.assertEqual(h.va + 7 + _st.unpack_from("<i", h.new, 3)[0], literal, name)
            code = h.new.rstrip(b"\xcc")
            self.assertEqual(set(h.new[len(code):]), {0xCC}, name)  # padding only after code
            call_at = len(code) - 5 - result_len - 5  # call precedes the movzbl result save
            self.assertEqual(code[call_at], 0xE8, name)
            self.assertEqual(h.va + call_at + 5 + _st.unpack_from("<i", code, call_at + 1)[0], 0x140244280, name)
            self.assertEqual(code[-5], 0xE9, name)
            self.assertEqual(h.va + len(code) + _st.unpack_from("<i", code, len(code) - 4)[0], join, name)
        # Bullet profiler off: entry byte becomes ret, rest nop padding.
        for name in ("bullet_profiler_begin_off", "bullet_profiler_end_off"):
            h = next(x for x in patch.HUNKS if x.name == name)
            self.assertEqual(h.new, b"\xc3" + b"\x90" * (len(h.new) - 1), name)
            self.assertNotEqual(h.old[0], 0xC3, name)
        # Substep caps: r8d imm 1000 -> 4, nothing else changes.
        for name in ("substep_cap_main", "substep_cap_wrapper_a", "substep_cap_wrapper_b"):
            h = next(x for x in patch.HUNKS if x.name == name)
            self.assertEqual(h.old, bytes.fromhex("41b8e8030000"), name)
            self.assertEqual(h.new, bytes.fromhex("41b804000000"), name)
        # Wrapper fixed dt: double 1/180 -> 1/60 (ratio ~3).
        h = next(x for x in patch.HUNKS if x.name == "wrapper_fixed_dt_60hz")
        old_v = _st.unpack("<d", h.old)[0]
        new_v = _st.unpack("<d", h.new)[0]
        self.assertAlmostEqual(old_v, 1.0 / 180.0, places=7)
        self.assertAlmostEqual(new_v, 1.0 / 60.0, places=7)
        self.assertAlmostEqual(new_v / old_v, 3.0, places=6)
        # Divisor force-60: every patched immediate becomes exactly 60.0f.
        for name, old_f in (("divisor_ctor_60", 180.0), ("divisor_write180_60", 180.0), ("divisor_write120_60", 120.0)):
            h = next(x for x in patch.HUNKS if x.name == name)
            self.assertEqual(_st.unpack("<f", h.old)[0], old_f, name)
            self.assertEqual(_st.unpack("<f", h.new)[0], 60.0, name)
        # Solver iteration cap: mov edi,[rbp+0x28]; cmp edi,5; jle +5 -> xor at +13; mov edi,5.
        h = next(x for x in patch.HUNKS if x.name == "solver_iterations_cap7")
        self.assertEqual(h.old, bytes.fromhex("8bbe28010000 3b7d28 0f4e7d28"))
        self.assertEqual(h.new, bytes.fromhex("8b7d28 83ff07 7e05 bf07000000"))
        self.assertEqual(h.new[6], 0x7E)  # jle
        self.assertEqual(h.va + 8 + h.new[7], h.va + 13)  # lands exactly on xor ebx,ebx after the hunk
        h = next(x for x in patch.HUNKS if x.name == "solver_iterations_default7")
        self.assertEqual((h.old, h.new), (b"\x0a", b"\x07"))
        # integrate-skip trampoline/cave rel32s.
        tramp = next(x for x in patch.HUNKS if x.name == "integrate_skip_sleeping_tramp")
        cave = next(x for x in patch.HUNKS if x.name == "integrate_skip_sleeping_cave")
        self.assertEqual(tramp.va + 5 + _st.unpack_from("<i", tramp.new, 1)[0], cave.va)
        self.assertEqual(cave.new[:2], bytes.fromhex("0f85"))
        self.assertEqual(cave.va + 6 + _st.unpack_from("<i", cave.new, 2)[0], 0x14013E805)
        self.assertEqual(cave.new[6:13], bytes.fromhex("80bbb001000002"))
        self.assertEqual(cave.new[13:15], bytes.fromhex("0f84"))
        cave2 = next(x for x in patch.HUNKS if x.name == "integrate_skip_worldx_cave2")
        stub = next(x for x in patch.HUNKS if x.name == "integrate_skip_movaps_stub")
        self.assertEqual(cave.va + 19 + _st.unpack_from("<i", cave.new, 15)[0], cave2.va)
        self.assertEqual(cave.va + 24 + _st.unpack_from("<i", cave.new, 20)[0], stub.va)
        # cave2: cmp qword [rbx+0xf0],0; je -> movaps stub; jmp -> skip.
        self.assertEqual(cave2.new[:8], bytes.fromhex("4883bbf000000000"))
        self.assertEqual(cave2.va + 14 + _st.unpack_from("<i", cave2.new, 10)[0], stub.va)
        self.assertEqual(cave2.va + 19 + _st.unpack_from("<i", cave2.new, 15)[0], 0x14013E805)
        # stub: movaps xmm1,xmm6; jmp 0x14013e7d7 (never target e7d4: inside trampoline).
        self.assertEqual(stub.new[:3], bytes.fromhex("0f28ce"))
        self.assertEqual(stub.va + 8 + _st.unpack_from("<i", stub.new, 4)[0], 0x14013E7D7)
        # tile ensure dedup chain: tramp->A, A je->NF(E+13) jmp->B, B je->FOUND(E) jmp->C,
        # C je->NF jmp->D, D jb/jmp->B, E jmps->epilogue/append tail.
        _dt = next(x for x in patch.HUNKS if x.name == "tile_ensure_dedup_tramp")
        _da = next(x for x in patch.HUNKS if x.name == "tile_ensure_dedup_cave_a")
        _db = next(x for x in patch.HUNKS if x.name == "tile_ensure_dedup_cave_b")
        _dc = next(x for x in patch.HUNKS if x.name == "tile_ensure_dedup_cave_c")
        _dd = next(x for x in patch.HUNKS if x.name == "tile_ensure_dedup_cave_d")
        _de = next(x for x in patch.HUNKS if x.name == "tile_ensure_dedup_cave_e")
        self.assertEqual(_dt.va + 5 + _st.unpack_from("<i", _dt.new, 1)[0], _da.va)
        self.assertEqual(_da.va + 20 + _st.unpack_from("<i", _da.new, 16)[0], _de.va + 13)
        self.assertEqual(_da.va + 25 + _st.unpack_from("<i", _da.new, 21)[0], _db.va)
        self.assertEqual(_db.va + 17 + _st.unpack_from("<i", _db.new, 13)[0], _de.va)
        self.assertEqual(_db.va + 22 + _st.unpack_from("<i", _db.new, 18)[0], _dc.va)
        self.assertEqual(_dc.va + 9 + _st.unpack_from("<i", _dc.new, 5)[0], _de.va + 13)
        self.assertEqual(_dc.va + 16 + _st.unpack_from("<i", _dc.new, 12)[0], _dd.va)
        self.assertEqual(_dd.va + 9 + _st.unpack_from("<i", _dd.new, 5)[0], _db.va)
        self.assertEqual(_dd.va + 16 + _st.unpack_from("<i", _dd.new, 12)[0], _db.va)
        self.assertEqual(_de.va + 13 + _st.unpack_from("<i", _de.new, 9)[0], 0x1405D8D5F)
        self.assertEqual(_de.va + 18 + _st.unpack_from("<i", _de.new, 14)[0], 0x1405D8CB6)
        # steam ticket pump: tramp -> cave; cave jmp -> Sleep call.
        _pt = next(x for x in patch.HUNKS if x.name == "steam_ticket_pump_tramp")
        _pc = next(x for x in patch.HUNKS if x.name == "steam_ticket_pump_cave")
        self.assertEqual(_pt.va + 5 + _st.unpack_from("<i", _pt.new, 1)[0], _pc.va)
        self.assertEqual(_pc.va + 16 + _st.unpack_from("<i", _pc.new, 12)[0], 0x14029CCDC)
        # phys scan: early-out jmp -> test r9b; div tramp -> cave; cave jmp -> scan body.
        eo = next(x for x in patch.HUNKS if x.name == "phys_scan_early_out")
        self.assertEqual(eo.va + 8 + _st.unpack_from("<i", eo.new, 4)[0], 0x14064FFC2)
        tr = next(x for x in patch.HUNKS if x.name == "phys_scan_div_tramp")
        cv = next(x for x in patch.HUNKS if x.name == "phys_scan_div_cave")
        self.assertEqual(tr.va + 5 + _st.unpack_from("<i", tr.new, 1)[0], cv.va)
        self.assertEqual(cv.va + 13 + _st.unpack_from("<i", cv.new, 9)[0], 0x14064FFA7)
        # sleep timer: rip-relative targets old 2.0 const -> new 0.25 const.
        h = next(x for x in patch.HUNKS if x.name == "sleep_timer_025")
        self.assertEqual(h.va + 8 + _st.unpack_from("<i", h.old, 4)[0], 0x140C79EE0)
        self.assertEqual(h.va + 8 + _st.unpack_from("<i", h.new, 4)[0], 0x140B72F10)
        # manifold buffer retention.
        for name in ("manifold_buffer_keep_free", "manifold_buffer_keep_ptr"):
            h = next(x for x in patch.HUNKS if x.name == name)
            self.assertEqual(set(h.new), {0x90}, name)
        h = next(x for x in patch.HUNKS if x.name == "manifold_buffer_keep_cap")
        self.assertEqual(h.new, bytes.fromhex("c78344020000 00000000 90"))
        # Sleep/manifold hunks are disabled by default (broke large-vehicle spawning);
        # MP hunks are disabled where their descriptions flag unverified semantics.
        self.assertEqual(
            {x.name for x in patch.HUNKS if x.disabled},
            {"attic_f2_mark_sent_cave", "attic_f2_mark_sent_tramp", "attic_f2_writer_zero_cave", 
             "attic_f2_writer_zero_tramp", "attic_f2_writer_hit_clear_cave", 
             "attic_f2_writer_hit_clear_tramp", "attic_f2f4_serialize_gate_cave", 
             "attic_f2f4_serialize_gate_cave_1", "attic_f2f4_serialize_gate_cave_2", 
             "attic_f2f4_serialize_gate_tramp", "attic_f3_subtype_guard_cave", "attic_f3_subtype_guard_tramp", 
             "attic_f3_tile_resend_1800", "attic_f4_budget_init_cave", "attic_f4_budget_init_tramp", 
             "disclaimer_redirect_footer", "disclaimer_redirect_warning", "integrate_skip_movaps_stub", 
             "integrate_skip_sleeping_cave", "integrate_skip_sleeping_tramp", "integrate_skip_worldx_cave2", 
             "manifold_buffer_keep_cap", "manifold_buffer_keep_free", "manifold_buffer_keep_ptr", 
             "mp04_accumulator_phase_reset_cave", "mp04_accumulator_phase_reset_cave_1", 
             "mp04_accumulator_phase_reset_cave_2", "mp04_accumulator_phase_reset_cave_3", 
             "mp04_accumulator_phase_reset_tramp", "mp05_profile_bit_c2s_client_cave", 
             "mp05_profile_bit_c2s_client_cave_1", "mp05_profile_bit_c2s_client_cave_2", 
             "mp05_profile_bit_c2s_client_tramp", "mp05_profile_bit_c2s_host_cave", 
             "mp05_profile_bit_c2s_host_cave_1", "mp05_profile_bit_c2s_host_cave_2", 
             "mp05_profile_bit_c2s_host_tramp", "mp05_profile_bit_host_reader_cave", 
             "mp05_profile_bit_host_reader_cave_1", "mp05_profile_bit_host_reader_cave_2", 
             "mp05_profile_bit_host_reader_cave_3", "mp05_profile_bit_host_reader_tramp", 
             "mp05_profile_bit_s2c_sender_cave", "mp05_profile_bit_s2c_sender_cave_1", 
             "mp05_profile_bit_s2c_sender_cave_2", "mp05_profile_bit_s2c_sender_cave_3", 
             "mp05_profile_bit_s2c_sender_cave_4", "mp05_profile_bit_s2c_sender_cave_5", 
             "mp05_profile_bit_s2c_sender_tramp", "mp07_lookup_fallback_entry_cave", 
             "mp07_lookup_fallback_entry_tramp", "mp07_lookup_fallback_epi_cave", 
             "mp07_lookup_fallback_hit_cave", "mp07_lookup_fallback_hit_tramp", 
             "mp07_lookup_fallback_miss_cave", "mp07_lookup_fallback_miss_tramp", "mp18_lua_mem_cap_cave", 
             "mp18_lua_mem_cap_cave_1", "mp18_lua_mem_cap_cave_2", "mp18_lua_mem_cap_cave_3", 
             "mp18_lua_mem_cap_cave_4", "mp18_lua_mem_cap_cave_5", "mp18_lua_mem_cap_cave_6", 
             "mp18_lua_mem_cap_cave_7", "mp18_lua_mem_cap_tramp", "mp27_join_alloc_floor_exit", 
             "mp28_submitter_skip_busy_cave", "mp28_submitter_skip_busy_cave_1", 
             "mp28_submitter_skip_busy_cave_2", "mp28_submitter_skip_busy_cave_3", 
             "mp28_submitter_skip_busy_cave_4", "mp28_submitter_skip_busy_cave_5", 
             "mp28_submitter_skip_busy_cave_6", "mp28_submitter_skip_busy_tramp", "mp39_enqueue_mask_cave", 
             "mp39_enqueue_mask_tramp", "mp54_pickup_stamp_cave", "mp54_pickup_stamp_cave_1", 
             "mp54_pickup_stamp_cave_2", "mp54_pickup_stamp_cave_3", "mp54_pickup_stamp_cave_4", 
             "mp54_pickup_stamp_cave_5", "mp54_pickup_stamp_tramp", "mp55_gate_edit_vehicle_cave", 
             "mp55_gate_edit_vehicle_cave_1", "mp55_gate_edit_vehicle_cave_2", "mp55_gate_edit_vehicle_cave_3", 
             "mp55_gate_edit_vehicle_cave_4", "mp55_gate_edit_vehicle_tramp", "mp55_gate_research_cave", 
             "mp55_gate_research_cave_1", "mp55_gate_research_cave_2", "mp55_gate_research_cave_3", 
             "mp55_gate_research_cave_4", "mp55_gate_research_tramp", "mp55_gate_teleport_cave", 
             "mp55_gate_teleport_cave_1", "mp55_gate_teleport_cave_2", "mp55_gate_teleport_cave_3", 
             "mp55_gate_teleport_cave_4", "mp55_gate_teleport_tramp", "mp55_gate_vehicle_data_cave", 
             "mp55_gate_vehicle_data_cave_1", "mp55_gate_vehicle_data_cave_2", "mp55_gate_vehicle_data_cave_3", 
             "mp55_gate_vehicle_data_cave_4", "mp55_gate_vehicle_data_tramp", "mp55_gate_workbench_cave", 
             "mp55_gate_workbench_cave_1", "mp55_gate_workbench_cave_2", "mp55_gate_workbench_cave_3", 
             "mp55_gate_workbench_cave_4", "mp55_gate_workbench_tramp", "mp57_voice_blob_cap_cave", 
             "mp57_voice_blob_cap_cave_1", "mp57_voice_blob_cap_cave_2", "mp57_voice_blob_cap_tramp", 
             "mp58_wire14_destroy_cave", "mp58_wire14_destroy_cave_1", "mp58_wire14_destroy_cave_10", 
             "mp58_wire14_destroy_cave_11", "mp58_wire14_destroy_cave_12", "mp58_wire14_destroy_cave_13", 
             "mp58_wire14_destroy_cave_14", "mp58_wire14_destroy_cave_15", "mp58_wire14_destroy_cave_16", 
             "mp58_wire14_destroy_cave_17", "mp58_wire14_destroy_cave_18", "mp58_wire14_destroy_cave_19", 
             "mp58_wire14_destroy_cave_2", "mp58_wire14_destroy_cave_20", "mp58_wire14_destroy_cave_3", 
             "mp58_wire14_destroy_cave_4", "mp58_wire14_destroy_cave_5", "mp58_wire14_destroy_cave_6", 
             "mp58_wire14_destroy_cave_7", "mp58_wire14_destroy_cave_8", "mp58_wire14_destroy_cave_9", 
             "mp58_wire14_destroy_tramp", "mp64_tick_backlog_5", "sleep_timer_025", "mp15_mod_recv_binary_mode", "mp15_mod_send_binary_mode",
             "sync_skip_act3", 
             "tile_ensure_dedup_cave_a", "tile_ensure_dedup_cave_b", "tile_ensure_dedup_cave_c", 
             "tile_ensure_dedup_cave_d", "tile_ensure_dedup_cave_e", "tile_ensure_dedup_tramp"})
        # Lookup length trampoline/cave rel32s.
        tramp = next(x for x in patch.HUNKS if x.name == "lookup_len_tramp")
        cave = next(x for x in patch.HUNKS if x.name == "lookup_len_cave")
        self.assertEqual(tramp.va + 5 + _st.unpack_from("<i", tramp.new, 1)[0], cave.va)
        self.assertEqual(cave.new[:3], bytes.fromhex("3b5608"))
        self.assertEqual(cave.va + 9 + _st.unpack_from("<i", cave.new, 5)[0], 0x1404D14A9)  # jne next-entry
        self.assertEqual(cave.va + 21 + _st.unpack_from("<i", cave.new, 17)[0], 0x140184CC0)  # call reserve
        self.assertEqual(cave.va + 26 + _st.unpack_from("<i", cave.new, 22)[0], 0x1404D13A3)  # jmp back
        # Loadview borrow stubs must set r13 (49 89 fd), never r15 (49 89 ff).
        for name in ("loadview_tmp_borrow", "loadview_backups_borrow"):
            h = next(x for x in patch.HUNKS if x.name == name)
            self.assertIn(bytes.fromhex("4989fd"), h.new, name)
            self.assertNotIn(bytes.fromhex("4989ff"), h.new, name)
        # Registry lookup trampoline/cave rel32s.
        tramp = next(x for x in patch.HUNKS if x.name == "registry_len_tramp")
        cave = next(x for x in patch.HUNKS if x.name == "registry_len_cave")
        self.assertEqual(tramp.va + 5 + _st.unpack_from("<i", tramp.new, 1)[0], cave.va)
        self.assertEqual(cave.new[:6], bytes.fromhex("8b96f0000000"))
        self.assertEqual(cave.new[6:10], bytes.fromhex("413b5508"))
        self.assertEqual(cave.va + 16 + _st.unpack_from("<i", cave.new, 12)[0], 0x1402B4828)  # jne miss tail
        self.assertEqual(cave.va + 26 + _st.unpack_from("<i", cave.new, 22)[0], 0x1402B471F)  # jmp back
        # Sync skip: cmp eax,5 -> cmp eax,3 (imm byte only).
        h = next(x for x in patch.HUNKS if x.name == "sync_skip_act3")
        self.assertEqual((h.old, h.new), (b"\x05", b"\x03"))
        # Brand strings: Stormworks -> Physicsworks, equal length, pad-verified spans.
        for name in ("brand_welcome", "brand_shirt", "brand_hoodie", "brand_xmas2", "brand_early_access", "brand_now_released"):
            h = next(x for x in patch.HUNKS if x.name == name)
            self.assertIn(b"Stormworks", h.old, name)
            self.assertIn(b"Physicsworks", h.new, name)
            self.assertNotIn(b"Stormworks", h.new, name)
        # Disclaimer: redirect disp32 lands on storage; storage is text+NUL.
        redir = next(x for x in patch.HUNKS if x.name == "disclaimer_redirect")
        store = next(x for x in patch.HUNKS if x.name == "disclaimer_storage")
        self.assertEqual(redir.va + 7 + _st.unpack_from("<i", redir.new, 3)[0], store.va)
        redir2 = next(x for x in patch.HUNKS if x.name == "disclaimer_redirect_loading")
        self.assertEqual(redir2.va + 7 + _st.unpack_from("<i", redir2.new, 3)[0], store.va)
        redir3 = next(x for x in patch.HUNKS if x.name == "disclaimer_redirect_warning")
        self.assertEqual(redir3.va + 7 + _st.unpack_from("<i", redir3.new, 3)[0], store.va)
        redir4 = next(x for x in patch.HUNKS if x.name == "disclaimer_redirect_footer")
        self.assertEqual(redir4.va + 7 + _st.unpack_from("<i", redir4.new, 3)[0], store.va)
        self.assertTrue(store.new.startswith(b"PhysicsWorks is a heavy reworking of Stormworks"))
        self.assertEqual(store.new[-1:], b"\x00")
        self.assertEqual(set(store.old), {0})
        # Hook limits: cmp imm32 1000 -> 30000.
        for name in ("hook_limit_component_30s", "hook_limit_playlist_30s"):
            h = next(x for x in patch.HUNKS if x.name == name)
            self.assertEqual(h.old, bytes.fromhex("3de8030000"), name)
            self.assertEqual(h.new, bytes.fromhex("3d30750000"), name)


class RoundTrip(unittest.TestCase):
    def test_status_apply_revert(self):
        data = synthetic()
        overall, states = patch.patch_status(data, HUNKS)
        self.assertEqual(overall, "unpatched")
        self.assertEqual(set(states.values()), {"original"})

        patched = patch.apply_patches(data, HUNKS)
        self.assertEqual(patch.patch_status(patched, HUNKS)[0], "patched")
        self.assertEqual(get(patched, 0x1010, 5), H1.new)
        self.assertEqual(get(patched, 0x1020, 5), H2.new)
        # context span untouched, everything outside the hunks identical
        self.assertEqual(get(patched, 0x1030, 5), H2.context[0][1])
        diffs = [i for i, (a, b) in enumerate(zip(data, patched)) if a != b]
        self.assertEqual(len(diffs), 1 + 5)  # 1 byte in h1, 5 in h2

        self.assertEqual(patch.revert_patches(patched, HUNKS), data)

    def test_partial_apply_completes(self):
        # One hunk already patched (e.g. an older patcher version): apply
        # must complete the rest, and be a no-op on a fully patched image.
        partial = put(synthetic(), 0x1010, H1.new)
        self.assertEqual(patch.patch_status(partial, HUNKS)[0], "mixed")
        full = patch.apply_patches(synthetic(), HUNKS)
        self.assertEqual(patch.apply_patches(partial, HUNKS), full)
        self.assertEqual(patch.apply_patches(full, HUNKS), full)
        self.assertEqual(patch.revert_patches(full, HUNKS), synthetic())

    def test_mismatch_and_mixed_refused(self):
        data = synthetic()
        corrupt = put(data, 0x1010, b"\xb8\x99\x00\x00\x00")
        self.assertEqual(patch.patch_status(corrupt, HUNKS)[0], "mismatch")
        with self.assertRaises(patch.PatchError):
            patch.apply_patches(corrupt, HUNKS)

        mixed = patch.apply_patches(data, HUNKS)
        mixed = put(mixed, 0x1010, H1.old)  # h1 back to original, h2 patched
        self.assertEqual(patch.patch_status(mixed, HUNKS)[0], "mixed")
        # partial states are completable/revertible per-hunk, not an error
        self.assertEqual(patch.revert_patches(mixed, HUNKS), data)
        self.assertEqual(patch.apply_patches(mixed, HUNKS), patch.apply_patches(data, HUNKS))

    def test_context_mismatch_refused(self):
        data = put(synthetic(), 0x1030, bytes.fromhex("e800000000"))
        self.assertEqual(patch.patch_status(data, HUNKS)[0], "mismatch")
        with self.assertRaises(patch.PatchError):
            patch.apply_patches(data, HUNKS)

    def test_va_to_offset_bounds(self):
        imagebase, sections = patch.parse_pe(build_pe())
        self.assertEqual(patch.va_to_offset(BASE + 0x1010, imagebase, sections), 0x410)
        with self.assertRaises(patch.PatchError):
            patch.va_to_offset(BASE + 0x9000, imagebase, sections)


class CliRoundTrip(unittest.TestCase):
    def run_main(self, args):
        out, err = io.StringIO(), io.StringIO()
        with contextlib.redirect_stdout(out), contextlib.redirect_stderr(err):
            code = patch.main(args, hunks=HUNKS)
        return code, out.getvalue(), err.getvalue()

    def test_check_apply_revert_in_place(self):
        with tempfile.TemporaryDirectory() as td:
            exe = Path(td) / "stormworks64.exe"
            exe.write_bytes(synthetic())
            original_sha = patch.sha256_hex(exe.read_bytes())

            code, out, _ = self.run_main([str(exe)])
            self.assertEqual(code, 0, out)
            self.assertIn("status: unpatched", out)

            code, out, err = self.run_main([str(exe), "--apply"])
            self.assertEqual(code, 3, out + err)  # unknown hash refused without the flag
            self.assertEqual(patch.sha256_hex(exe.read_bytes()), original_sha)

            code, out, err = self.run_main([str(exe), "--apply", "--allow-unknown-hash"])
            self.assertEqual(code, 0, out + err)
            self.assertTrue(Path(str(exe) + ".pre-patch.bak").is_file())
            self.assertNotEqual(patch.sha256_hex(exe.read_bytes()), original_sha)
            patched_sha = patch.sha256_hex(exe.read_bytes())

            code, out, _ = self.run_main([str(exe), "--apply", "--allow-unknown-hash"])
            self.assertEqual(code, 0, out)  # idempotent
            self.assertEqual(patch.sha256_hex(exe.read_bytes()), patched_sha)

            code, out, err = self.run_main([str(exe), "--revert"])
            self.assertEqual(code, 0, out + err)
            self.assertEqual(patch.sha256_hex(exe.read_bytes()), original_sha)

    def test_only_subset_revert(self):
        with tempfile.TemporaryDirectory() as td:
            exe = Path(td) / "stormworks64.exe"
            exe.write_bytes(synthetic())
            original_sha = patch.sha256_hex(exe.read_bytes())
            code, out, err = self.run_main([str(exe), "--apply", "--allow-unknown-hash"])
            self.assertEqual(code, 0, out + err)
            code, out, err = self.run_main([str(exe), "--revert", "--only", "h1"])
            self.assertEqual(code, 0, out + err)
            overall, states = patch.patch_status(exe.read_bytes(), HUNKS)
            self.assertEqual(states, {"h1": "original", "h2": "patched"})
            code, out, err = self.run_main([str(exe), "--revert", "--only", "nosuchhunk"])
            self.assertEqual(code, 2, out + err)
            code, out, err = self.run_main([str(exe), "--revert", "--only", "h2"])
            self.assertEqual(code, 0, out + err)
            self.assertEqual(patch.sha256_hex(exe.read_bytes()), original_sha)

    def test_apply_to_output_copy_leaves_source_alone(self):
        with tempfile.TemporaryDirectory() as td:
            exe = Path(td) / "stormworks64.exe"
            out = Path(td) / "stormworks64-patched.exe"
            exe.write_bytes(synthetic())
            original_sha = patch.sha256_hex(exe.read_bytes())

            code, stdout, err = self.run_main([str(exe), "--apply", "--output", str(out), "--allow-unknown-hash"])
            self.assertEqual(code, 0, stdout + err)
            self.assertEqual(patch.sha256_hex(exe.read_bytes()), original_sha)
            self.assertEqual(patch.patch_status(out.read_bytes(), HUNKS)[0], "patched")


if __name__ == "__main__":
    unittest.main()
