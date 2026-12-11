# Spacefix noclip pin (installed ef7b build): catch the bind-entry table base
# at entry construction, then hardware-watch the action_noclip entry id field.
# Usage:
#   1) Launch game attached from the start if possible:
#      gdb -p $(pgrep -f stormworks64.exe | head -1) -x scripts/noclip_watch.gdb
#      (builder runs at startup/settings build; re-entering settings re-fires it)
#   2) Go on-foot in SP, press the noclip keybind (Insert).
# The watchpoint on [table+0x2798] (id 0x73) fires on handler reads; type 5
# field at +0x279c. Dump registers/stack at hit to identify the handler fn.
set pagination off
set confirm off

break *0x140276519
commands
  silent
  printf "noclip bind entry built: table r14=%p id/type at [r14+0x2798]\n", $r14
  printf "entry bytes: "
  x/16xb $r14+0x2788
  continue
end

printf "noclip watch armed - builder breakpoint at 0x140276519 (mov [r14+0x2798],0x73)\n"
continue
