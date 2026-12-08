# REA Reverse Engineering Notes: Stormworks main executable

Target: `/home/cloud/.local/share/Steam/steamapps/common/Stormworks/stormworks64.exe`  
Analysis provider: REA + Ghidra 12.2  
Date analyzed: 2026-12-08

## Binary identity
- File: `stormworks64.exe`
- Format: PE32+ (MS Windows GUI)
- Architecture: x86-64
- Image base: `0x140000000`
- SHA-256: `d854d69835917fc538e1a47216679729d26550ac96f94fead69109d8480c86e0`
- Size: 13,960,192 bytes (on disk)

## Binary overview (Ghidra)
- Segments: 9
  - Headers: `0x140000000`-`0x140000400` (1,024 bytes)
  - `.text`: `0x140001000`-`0x140a97000` (11,100,160 bytes)
  - `.rdata`: `0x140a97000`-`0x140cb9000` (2,236,416 bytes)
  - `.data`: `0x140cb9000`-`0x140d20000` (421,888 bytes)
  - `.pdata`: `0x140d20000`-`0x140d6e000` (319,488 bytes)
  - `_RDATA`: `0x140d6e000`-`0x140d6f000` (4,096 bytes)
  - `.rsrc`: `0x140d6f000`-`0x140d78000` (36,864 bytes)
  - `.reloc`: `0x140d78000`-`0x140d8f000` (94,208 bytes)
  - `tdb`: `0xff00000000`-`0xff00001850` (6,224 bytes)
- Procedure count: 23,082
- String count: 20,046

## Entry point / startup
- CRT entry: `__scrt_common_main_seh` at `0x14095ce34`
- Effective WinMain / app entry: `FUN_14089bf90` at `0x14089bf90` (called from CRT with image base `0x140000000`)

### Observed startup sequence in `FUN_14089bf90`
1. Initializes a debug logger writing to `log.txt` (`c_debug_logger` vtable).
2. Calls `SteamAPI_Init()`.
   - On failure: `OutputDebugStringA("SteamAPI_Init() failed\n")`, then a `MessageBoxA` with text:
     - `"Steam must be running to play this game (SteamAPI_Init() failed).\n"`
     - Title: `"Fatal Error"`
   - Then constructs an error message and shows another message box before returning `1`.
3. On success:
   - Initializes Steam internal contexts (`SteamInternal_ContextInit`).
   - Reads a Steam value (`0x8bea2` check) and sets `DAT_140cefab8`.
   - Calls helper `FUN_140189400` and related init.
   - Calls `FUN_14089c3d0`, `FUN_14027bb20`, `FUN_1402799f0`.
   - Runs a main loop via `FUN_14089c630` / `FUN_14089c620` with timing/sleep logic (1000 ms based divisor).
   - Calls cleanup routines `FUN_14089c480`, `FUN_1401cc740`, `FUN_1401c3660`.

## Function samples
- `FUN_140001000` at `0x140001000`: tiny (26 bytes), calls atexit target `0x14095cce4`.
- `__scrt_common_main_seh` at `0x14095ce34`: standard Visual Studio 2019 CRT SEH main wrapper; calls `FUN_14089bf90` (WinMain) with `_get_narrow_winmain_command_line()`.

## Strings / feature hints
- REA search for `"Stormworks"` found 89 matching strings.
- REA search for `"mission"` found 161 matching strings.
- REA search for procedures containing `"main"` found 3 (`__scrt_common_main_seh`, `_get_narrow_winmain_command_line`, `__remainder_piby2d2f_forC`).

## Analysis environment / recovery
- Default Ghidra heap (2 GiB) OOM’d during `Constant Propagation` analysis.
- Fixed by setting `GHIDRA_HEADLESS_MAXMEM=12G` in the REA MCP environment.
- Default startup deadline (330,000 ms) was too short; raised `ghidra.startup_timeout_ms` to `1,800,000` ms.
- No PDB/DWARF symbols were available; Ghidra performed full auto-analysis.

## Suggested next steps
- Decompile functions referenced by WinMain (`FUN_14089c3d0`, `FUN_14089c690`, `FUN_14089c630`, `FUN_14089c620`, `FUN_14089c480`).
- Trace xrefs to strings such as `"mission"`, `"vehicle"`, `"save"`, `"load"`.
- Inspect imports and call graph around Steam API usage.
- Annotate recovered functions in Ghidra via REA (`annotate_native_function`, `set_address_name`).

## Evidence
- REA evidence IDs retained in this session (examples):
  - `ev_226a0a736f73660f4e3d5ab9ed0ef555bd15ba67bc80df9b680340b3eb4c3d0f` (binary overview)
  - `ev_42ece01621c27ce6102c0a0831f432376f5785237968b0d06d01c4a04921b99b` (procedure info: `FUN_140001000`)
  - `ev_dec58bf03e30381340235084bb0e970e422c4e9ebe376ea94248d0137a5278c3` (search strings: "Stormworks")
- REA session is still open for further investigation.
