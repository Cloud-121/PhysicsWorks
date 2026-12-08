# Notes from the check-in job

Analysis done while merging the workers' names into the Ghidra config (`ghidra/`), under the
same rules as the worker logs: every claim has an address behind it, and these are leads, not
verified fact. Decompiler output was only read locally; none of it is reproduced here.

## 2026-12-08 21:19 UTC

- What I looked at: the five addresses where workers A and B exported different names from
  their Ghidra checkpoints (A read them as network/save code, B as rendering). Checked callers,
  callees, referenced strings and control flow in checkpoint A, plus both workers' logs.
- Concrete findings
  1. `time_ns_qpc` @ 0x140174d60: `QueryPerformanceCounter / QueryPerformanceFrequency` times
     1e9 (double constant at 0x140bb4b70), converted to uint64 with the MSVC 2^63 idiom
     (0x140bb4ca0): a monotonic nanosecond clock.
  2. `time_ms_since_start` @ 0x140174e40: `time_ns_qpc() / 1000000` minus the value cached on
     the first call (thread-safe static at 0x140cff628). 98 callers, so naming it makes a lot of
     timing code readable.
  3. `game_state_tick_update_main` @ 0x14084cc80 is a simulation tick, not a render frame. When
     `DAT_140cef64f` is set it runs a fixed-timestep loop: step length is 1000 / (this+0xce3e0)
     ms, the accumulator at this+0xce488 is clamped so at most two steps of backlog are kept, each
     step calls 0x14086a4c0, and ticks per second are measured as 1000.0 (float at 0x140bb4ce4)
     divided by the average step time over a timestamp ring buffer at this+0xce398. When the flag
     is clear it calls 0x14086cfa0 once instead. It also posts a
     `c_event_logic_to_game_refresh_player_list_ui` event. Its body makes no graphics calls (the
     only indirect call is a Steam interface method); whether 0x1407425a0 (called from both step
     functions) touches rendering is the open question in point 5.
  4. Spin-wait @ 0x1408496c0 (the `c_application_state_game` update-thread task per worker B's
     RTTI name): after one call to 0x14084cc80 it runs
     `do { now = time_ms_since_start(); } while (now - start < 16);`. There is no Sleep, yield or
     wait in that loop, so the thread keeps a CPU core busy for whatever is left of each 16 ms
     window, and other threads can't use that core meanwhile. Passed to worker I as a lead to
     confirm and to sweep the other callers of 0x140174e40 for the same pattern.
  5. 0x1407425a0 stays unsettled: its strings are all save-related ("Saving Game..",
     "autosave", "SAVE FAILED", "SERVER SAVE FAILED", "You may be out of disk space."), it is
     called from both step functions, and A and B describe different parts of it. Listed in
     `ghidra/CONFLICTS.md` for them to resolve with evidence.
- Names settled in `ghidra/overrides.txt` (evidence in each line): 0x14084cc80
  `game_state_tick_update_main`, 0x14086a4c0 `game_state_fixed_step`, 0x14086cfa0
  `network_session_tick`, 0x14084f550 `game_state_request_dispatch` (B: case 7 starts the
  simulation path, case 8 photo mode; it also opens the Discord, Steam workshop and YouTube links
  through `ShellExecuteA`).
- Proposed fixes (not applied)
  - Replace the spin in 0x1408496c0 with a real wait for most of the remaining time: a
    high-resolution waitable timer (`CreateWaitableTimerExW` with
    `CREATE_WAITABLE_TIMER_HIGH_RESOLUTION`), or `Sleep(remaining - 1)` followed by a short spin
    for the last millisecond. Same 16 ms pacing, without holding a core. Risk: tick jitter if the
    sleep overshoots; needs a before/after CPU and tick-rate measurement.
- Next step: worker I confirms the spin and sweeps the other timer callers; A and B settle
  0x1407425a0.
