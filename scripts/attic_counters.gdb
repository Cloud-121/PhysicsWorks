# Attic plan section 5 test 3 counters (installed ef7b build VAs).
# Usage (game already running under Proton/Steam):
#   gdb -p $(pgrep -f stormworks64.exe | head -1) -x scripts/attic_counters.gdb
# Breakpoints count silently; every 500th broadcast hit prints a rate line.
# Stop with Ctrl-C / kill, then: print counters (variables below stay in scope
# while inferior is stopped; on kill they are lost - prefer Ctrl-C detach).
set pagination off
set confirm off
set print pretty off

# Module base check: PE preferred base 0x140000000 under Wine/Proton.
info proc mappings | grep -i stormworks64 | head -5

set $ensure = 0
set $broadcast = 0
set $exchange = 0
set $processor = 0
set $instantiate = 0
set $addtile = 0
set $triple = 0

break *0x1405d8bb0
commands
  silent
  set $ensure = $ensure + 1
  continue
end

break *0x1405e92a0
commands
  silent
  set $broadcast = $broadcast + 1
  if $broadcast % 500 == 0
    printf "broadcast=%d ensure=%d exchange=%d processor=%d instantiate=%d addtile=%d triple=%d\n", $broadcast, $ensure, $exchange, $processor, $instantiate, $addtile, $triple
  end
  continue
end

break *0x1405cfa60
commands
  silent
  set $exchange = $exchange + 1
  continue
end

break *0x1405d4d30
commands
  silent
  set $processor = $processor + 1
  continue
end

break *0x1405c97b0
commands
  silent
  set $instantiate = $instantiate + 1
  continue
end

break *0x14028dac0
commands
  silent
  set $addtile = $addtile + 1
  continue
end

break *0x1405e8f00
commands
  silent
  set $triple = $triple + 1
  continue
end

printf "attic counters armed: ensure broadcast exchange processor instantiate addtile triple\n"
continue
