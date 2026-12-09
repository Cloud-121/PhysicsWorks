# Worker K progress: asset streaming/loading & disk I/O

Area (per FOCUS.md): texture/mesh/voxel-chunk streaming and loading, workshop content
download/validation (generic pipeline), save-file **read**, general disk I/O patterns.

## 2026-12-08 22:55 UTC — first session (no prior PROGRESS-K.md existed)

### What I looked at this session
- Read `GOAL.md`, `FOCUS.md`, `game/stormworks64_rea_analysis.md`. No prior
  `PROGRESS-K.md` / `SYMBOLS-K.txt` existed, so this is the backfill session.
- Binary identity re-verified read-only: `sha256sum` =
  `d854d69835917fc538e1a47216679729d26550ac96f94fead69109d8480c86e0` (matches GOAL.md),
  14 MB, image base `0x140000000`.
- Cheap triage first: `objdump -p/-h`, `strings -t x` (144,768 lines, saved in
  `worker-K/scratch/strings.txt`), `r2 ii` imports.
- Then three fresh radare2 `aaa` runs (no project reuse, per FOCUS.md), scripts and
  cleaned output in `worker-K/scratch/`:
  - `r2_script.txt` → `r2_clean.txt`: `afl` (13,469 functions found by r2) + `axt`
    for every file-I/O import and for ~19 key strings (`.mesh`, `.xml`, `save.xml`,
    `/workshop/`, `Downloading mods...`, `STEAMUGC_INTERFACE_VERSION017`, etc.).
  - `r2_script2.txt` → `r2_pdf_clean.txt`: `pdf` + callers (`axt`) for 19 functions.
  - `r2_script3.txt` → `r2_pdf3_clean.txt`: same for 16 more functions.
- Limitation to remember: r2 reports 13,469 functions vs Ghidra's 23,082 in the prior
  analysis — r2 merges some functions (worst case below: one 68 KB "function").
  Absence of an r2 xref is therefore weaker evidence than a positive xref.

### Imports: there is almost no direct Win32 file I/O in game code
- Imported file APIs are only: `CreateFileW` (IAT `0x140a97178`), `ReadFile`
  (`0x140a970d8`), `WriteFile` (`0x140a97110`), `GetFileSizeEx` (`0x140a970e8`),
  `FindFirstFileW`/`FindNextFileW`/`FindFirstFileExW`/`FindClose`,
  `GetFileAttributesExW`, `SetFilePointerEx`, `CreateDirectoryW/A`,
  `RemoveDirectoryW`, `DeleteFileW`, `MoveFileExW` (full list in
  `scratch/r2_ii.txt`). **No `CreateFileA`, no MSVCRT/DLL CRT imports at all** —
  the MSVC CRT is statically linked, so game file reads go through CRT-internal
  `fopen`/`ifstream` code in the `0x1409cxxxx–0x1409dxxxx` range (that range holds
  nearly all direct `ReadFile`/`SetFilePointerEx` callers).
- Game-specific (non-CRT) direct callers are concentrated in two clusters:
  - `0x1401cc130–0x1401d1xxx`: the **crash reporter** (see finding 8 — not asset IO).
  - `0x1401f0000–0x1401f4xxx`: the general file/directory utility cluster (findings 1–5).
- Steam Workshop/UGC is **not** imported by name. `steam_api64.dll` imports are only
  the generic `SteamAPI_Init`, `SteamInternal_CreateInterface`,
  `SteamInternal_FindOrCreateUserInterface`, `SteamInternal_ContextInit`,
  `SteamAPI_RegisterCallResult`, etc. (IAT `0x140a97ba0`+). UGC is reached through
  an interface vtable; the version string `"STEAMUGC_INTERFACE_VERSION017"`
  (`0x140b853f8`) has a single xref at `(nofunc) 0x1401895e1`, inside the Steam-init
  helper region (`FUN_140189400` in the prior analysis).

### Concrete findings

1. **User-data path resolver — `0x1401f43e0` (387 bytes, 48 xrefs / 37 callers).**
   Calls `SHGetFolderPathW`, appends the wide literal `"\\Stormworks\\"` at
   `0x140b93040`, then the caller's relative path. If `SHGetFolderPathW` fails the
   base is empty (fallback string at `0x140ae18ec` is `""`), i.e. paths become
   relative. A mode selector is compared against `[rax+8]` from getter
   `0x1401f4350` at `0x1401f4412`. This is the choke point for saves/vehicles/mods
   under the per-user Stormworks folder; almost every file helper below calls it.

2. **Directory listing — `0x1401f0680` (2102 bytes, 43 xrefs / 30 callers).**
   Builds `pattern = <wide path> + "/*"` (`0x140b92fb0` at `0x1401f087c`), loops
   `FindFirstFileW` (`0x1401f08a2`) / `FindNextFileW` (`0x1401f0c25`), optionally
   sorts the `c_file_directory_entry` results (comparator vtable referenced at
   `0x1401f0d32`, `std::sort`-like call `0x1408b3ed0` at `0x1401f0d59` when stack
   flag `arg_310h` is set). Callers include the load-vehicle UI views
   (`c_ui_mission_editor_load_vehicle_view::virtual_312` ×4,
   `c_ui_vehicle_editor_load_microprocessor_view::virtual_312` ×3), main menu, and
   27 other functions — i.e. scans run **synchronously on the caller's thread**
   (collect-then-return, no caching inside the helper).
   - Length guard: at `0x1401f081f`, `cmp qword [r14+0x10], 0x101` — if the wide
     path length is > 257 chars it silently returns an empty listing.
   - CWD handling: saves the narrow CWD via CRT `0x1409b85d0(0,0)` at
     `0x1401f07b5`, copies it at `0x1401f07f9–0x1401f0809`, and restores it with
     `SetCurrentDirectoryA` at `0x1401f0d10` — but only on the
     `ERROR_NO_MORE_FILES` (0x12) exit (`0x1401f0c39`); other `FindNextFileW`
     errors skip the restore (no `chdir` inside the loop was observed, so this
     looks benign today, but it is a process-global CWD save/restore pattern).

3. **Recursive directory helpers (same cluster).**
   - `0x1401f4770` `remove_directory_recursive` (1031 B): `FindFirstFileW` on
     `path + "\\*"` (`0x140b93030`), recurses into subdirs (`0x1401f4a2f`),
     `DeleteFileW` files (`0x1401f4ab5`), `RemoveDirectoryW` (`0x1401f4b0a`),
     restores saved wide CWD (`0x1409b85f8(0,0)` at `0x1401f47b9` →
     `SetCurrentDirectoryW` at `0x1401f4b1e`). Same style guard: path length
     stored at `[rdi+0x10]`, `len-1 > 0x100` at `0x1401f4817` bails out entirely
     (nothing deleted). Only caller besides itself: `0x1401f3a80`.
   - `0x1401f40c0` `create_directories_recursive` (402 B): `CreateDirectoryW`,
     on failure recurses to the parent (`0x1401f4205`) and retries — classic
     `mkdir -p`. Wrapper `0x1401f3f50` strips the filename part
     (calls `0x1401f4570`) and ensures the parent dir exists (7 callers).
   - `0x1401f4260` (230 B): deletes via `SHFileOperationW` (`0x1401f42ee`) with
     `DeleteFileW` fallback (`0x1401f430f`); wrapper `0x1401f3c20` resolves the
     path first. `0x1401f0f90` also ends in `DeleteFileW` after referencing the
     `".bin"` literal (`0x140b93020`) — exact role unresolved (callers include
     `c_game_save_thread_task::virtual_8` and `0x140554680` ×2).

4. **File write helper (shared; hand-off to worker A) — `0x1401f1320` (808 B,
   28 xrefs / 24 callers).** This is a *writer*, not a reader: resolves the path
   via `0x1401f43e0`, ensures the parent directory via `0x1401f3f50`
   (`0x1401f1502`), opens with CRT `fopen` mode `"wb"` (`0x140b85100` at
   `0x1401f155c`, call `0x1409afc4c` at `0x1401f1568`), then writes the buffer
   (`[r14]` = data ptr, `[r14+8]` = length) in **4096-byte chunks**
   (`mov r15d, 0x1000` at `0x1401f1586`; `fwrite`-like CRT call `0x1409b188c` at
   `0x1401f15a9`, short-write → fail at `0x1401f15ae`), `fclose` (`0x1409b0454`).
   Callers include `c_game_save_thread_task::virtual_8` ×5 and both `save.xml`
   functions (`0x140277eb0`, `0x140278050`) — so the save *writer* side is here;
   the save *reader* counterpart was not in this helper (see Next step 4).
   Note the early-out `mov eax, 1` at `0x1401f1474` (condition unresolved).

5. **File existence / asset open (the read side).**
   - `0x1401f0220` (625 B, 8 callers): resolves path, trims leading `'/'`
     (`cmp word [rcx], 0x2f` loops at `0x1401f0320`/`0x1401f0360`), then
     `fopen(path, "rb")` (`0x140b8511c` at `0x1401f038b`) + `fclose`, returning
     `al = 1` at `0x1401f0401` on success. Existence-by-open, not
     `GetFileAttributes`.
   - `0x140183350` (656 B, 13 xrefs / 7 callers, incl.
     `mm_resource_program::virtual_8` = shader loading, mission editor ×4,
     `0x14057da40` ×4): a 6-case switch on a source/mode enum (`cmp r15d, 5` at
     `0x1401833d0`, jump table at `0x1401835e0`), each case resolving the path via
     `0x140182dd0` and opening `"rb"` (`0x140ae21a8`, CRT call `0x1409afcac`).
     This looks like the **asset-source selector** (e.g. `rom/` vs user folder vs
     workshop) — the most important unresolved piece for streaming. Its switch
     targets were not yet dissected.

6. **Asset extension allowlist — `0x140212050` (725 B, 3 callers: main-menu
   `virtual_176`, `0x140846630`, `0x140851de0`).** Takes a string by ref
   (`[rcx]` ptr, `[rcx+8]` len), scans backwards for `'.'`, takes the extension
   substring (`0x14017bc40`), then byte-compares (including the NUL) against, in
   order: `.xml` (`0x1402120d3`), `.ogg`, `.mesh` (`0x14021212c`), `.phys`,
   `.anim`, `.glslv`, `.glslf`, `.glslh`, `.txtr`, `.png`, `.txt`, `.bin`
   (`0x1402122a9`). Returns `al=1` on match (`0x1402122e7`). Two sharp edges:
   (a) comparison is **case-sensitive** — `.XML`/`.MESH` in a workshop folder
   would fail; (b) on **both** paths it destroys the input: frees the substring
   and zeroes the caller's length (`[rbx+8] = 0` at `0x1402122e3` / `0x14021230a`),
   so callers must pass a temporary.

7. **Streaming happens on worker threads (good), via thread-task vtables.**
   RTTI-derived names from r2 `afl`; vtables verified by searching the binary for
   the function-pointer qwords (2 slots each: slot0 = scalar-deleting dtor,
   slot1 = execute):
   - Pseudo-data tile (voxel/world chunk) load: vtable `0x140b92528`;
     execute `0x140572130` (241 B) builds a path, calls loader `0x140566ac0`
     (1292 B, only caller is this task), then `0x1402c4220`. `0x140566ac0`
     itself calls `0x1401f1900` (unexamined — probable binary file read),
     rapidxml-style helpers (`0x140190570`, `0x140190790`), and loops 16 times
     over `0x14091aa00` (`0x140566c32–0x140566d43`). Save counterpart:
     `thread_task_save_simulating_to_file` at `0x140572230`/`0x140575af0`.
   - Vehicle local load: vtable `0x140b0e630`; execute `0x1405493f0` (156 B)
     tail-calls `0x1404be600` (2648 B), which finds the `"vehicle"` XML node
     twice (rapidxml find at `0x1404be93e`, `0x1404bea4c`) and then runs a long
     construction sequence — i.e. vehicle XML parsing already happens off the
     calling thread.
   - Deferred texture creation: `c_resource_manager_deferred` events
     `event_create_object_texture` (`0x14020f200`) and
     `..._from_data` (`0x14020f2a0`) enqueue via `0x1401b2530` (246 B, 54 xrefs /
     30 callers — generic deferred-queue push, calls `0x1401b1510`); the
     from-data path calls `0x1401ad4a0` (431 B; 12 callers incl. UI image and
     menu). Texture GPU upload is deferred by design; the file read itself was
     not yet located (likely CRT `ifstream` in callers, or `0x140183350`).

8. **Crash-reporter file I/O (cluster `0x1401cc130–0x1401d1xxx`) — not asset
   streaming, recorded so nobody mistakes it for it.**
   - `0x1401cc1d0` init (only caller: WinMain `0x14089bf90`): `SHGetFolderPathW`
     + `"Stormworks"`, `CreateDirectoryW` ×2, `CreateThread`, events,
     `SetUnhandledExceptionFilter` + `AddVectoredExceptionHandler`.
   - `0x1401ccbe0` (907 B): enumerates modules (`Module32FirstW/NextW`), calls
     `MiniDumpWriteDump` (`0x1401cce03`), builds the JSON report via
     `0x1401ced70` (3120 B; fields `schema_version`, `summary`, `application` =
     `"Stormworks"`, `version` = `"v1.15.27"`, `build` =
     `"238617d774a458188f1dbc5618675885a35a8f81"`, `steam_id`, `process_id`,
     `time_utc`, `reason`, `threads`, `modules`, …), then writes a `.log` file
     (`L".log"` at `0x140b90fa8`) with `CreateFileW`+`WriteFile`.
   - `0x1401d0d90` (1044 B): uploads `.json`, `.log`, `.dmp` to host string
     `"geometa.co.uk"` (`0x1401d0fce`) via `0x1401d0870` (1311 B), which opens
     the local file (`CreateFileW` `OPEN_EXISTING`/`GENERIC_READ` at
     `0x1401d0905`), rejects size `<= 0` or `> 0x4000000` (64 MiB) via
     `GetFileSizeEx` (`0x1401d0930`), builds the URL
     `"/crash_report_api/upload_file?crash_id=" + … + "&token=" + … +
     "&filename=" + …` (literals at `0x140b90fc8`, `0x140b91050`, `0x140b91030`)
     in a 0x800-byte stack buffer, and streams it through an httplib
     `DataSink` lambda. Success is HTTP 200 (`cmp r15d, 0xc8` at `0x1401d0d55`).
     All synchronous, but crash-path only.

9. **Workshop scan (generic pipeline, part 1).**
   - `0x140601630` (984 B; only caller `0x1406001a0`): lists a directory with
     `0x1401f0680`, then per entry builds paths and calls `0x140601a10`.
   - `0x140601a10` (1410 B): references `"/mod.xml"` three times
     (`0x140601a7d`, `0x140601af6`, `0x140601b54`), calls the `"rb"` opener
     `0x140183350` and `0x1401f0220`.
   - `0x140211b90` (580 B; caller `0x140840120`): builds `"<dir>/mod.xml"`,
     reads it via the write-helper cluster's neighbour `0x1401f1320`-family call
     at `0x140211d2e` (that call target is `0x1401f1320` — recheck: pdf shows
     `call fcn.1401f1320`; given finding 4 this may be a *write-back* of a
     normalized descriptor, unresolved), then handles the `"workshop_id"` field
     via `0x1408f7620` (the only xref of `"workshop_id"` at `0x140b0f3a8`).
   - The UI string `"Downloading mods..."` (`0x140b0b500`) is referenced only
     inside the 68,094-byte r2 function `0x1401f7ce0` at `0x140207209`, which
     also holds `"The vehicle file you are trying to load could not be found."`
     (`0xba37d0` file offset / `0x140ba4fd0` VA) at `0x1401fc7d2`. r2 has merged
     many logical functions into this blob; treat it as "unresolved region
     containing the workshop-download UI + vehicle-load error paths", not as one
     real function. Steam download-state polling itself was **not** located this
     session (no UGC imports; must go through the interface vtable, see Next).

10. **String inventory relevant to loading.** `.mesh` literals: 448 (mostly a
    static mesh-name table in `.rdata`). `.xml`: 185. `.png`: 14. **`.vxl`: 0
    hits** — voxel data is not referenced by that extension anywhere in strings
    (consistent with pseudo-data tiles using `.bin`/custom names via
    `0x140566ac0`). `rom/` appears once as a literal; asset paths in strings are
    relative (`meshes/...`, `audio/...`, `data/...`, 144 `data/` hits), resolved
    against the install dir or the user folder by callers.
    RTTI class names confirmed present: `c_pseudo_data_tile::
    thread_task_load_file_to_simulating`, `c_vehicle_local_thread_task_load`,
    `c_game_save_thread_task`, `c_resource_manager_deferred` (texture/geometry
    events), `mm_resource_texture`, `c_steam_ugc_query_handler` (a
    `CCallResult<...SteamUGCQueryCompleted_t>` at file offset `0xcd8b40`),
    `std::filesystem_error`, `rapidxml::parse_error`, `std::basic_ifstream<char>`.

### Proposed fixes (write-ups only — nothing applied, per GOAL.md)
1. **Path-length guards silently hide content** (`0x1401f0680` at `0x1401f081f`:
   wide path `> 0x101` chars → empty listing; `0x1401f4770` at `0x1401f4817`:
   `len-1 > 0x100` → deletes nothing). The paths are already `std::wstring`s and
   `FindFirstFileW` handles long paths with a `\\?\` prefix or a long buffer, so
   the 257-char bailout is an unnecessary MAX_PATH-era limit. Proposed change:
   drop the bailout (keep a generous sanity cap, e.g. 32767) in both helpers.
   Why it helps: deep Workshop subscription paths
   (`…\steamapps\workshop\content\…\<id>\…`) plus long vehicle names are the
   most likely real-world hits; symptom would be "vehicles/mods missing from
   load list" with no error. Risk: callers with fixed `MAX_PATH` stack buffers
   downstream must be checked first (e.g. the 0x104-wide buffers in
   `0x1401d0870` are crash-only; the UI list views use wstrings).
2. **Extension check is case-sensitive and destructive** (`0x140212050`).
   Proposed: lower-case a *copy* of the extension before comparing, and stop
   zeroing the caller's string length on exit. Why: uppercase extensions from
   workshop uploads would be filtered out of load lists; the mutation is a
   footgun for any future caller that passes a live path string. Risk: low —
   callers currently already cope with the mutation, so removing it is
   behaviour-compatible unless a caller *depends* on the clear (check the 3
   callers first).
3. **Synchronous directory scans on UI threads** (`0x1401f0680` callers in
   `virtual_312` load-view update methods). Proposed (design-level, for the
   reconstruction): cache listings keyed by (resolved path, directory mtime) or
   scan on a thread task like the tile/vehicle loaders already do. Why: opening
   a load menu over a large workshop/user folder blocks on `FindFirst/Next`
   enumeration. Risk: cache invalidation on workshop downloads; the existing
   thread-task pattern (`mm_thread_task`) is the safer template.
4. No fix proposed for the crash-reporter IO (synchronous, 64 MiB cap) — it is
   crash-path only and blocking there is acceptable.

### Exact next step for the following session
1. Dissect `0x140182dd0` + the 6 switch cases of `0x140183350` (jump table at
   `0x1401835e0`): establish the asset-source priority (rom vs user vs workshop)
   and what each case returns. This is the streaming read path.
2. Dissect `0x1401f1900` (called by tile loader `0x140566ac0` at `0x140566ded`)
   and its caller list — suspected binary-read helper for `.bin`/`.txtr`/tile
   data. Also finish `0x140566ac0` (the 16× `0x14091aa00` loop).
3. Find the Steam UGC vtable calls: start at the
   `"STEAMUGC_INTERFACE_VERSION017"` xref `(nofunc) 0x1401895e1` and the
   `c_steam_ugc_query_handler` CallResult type; locate where download state is
   polled for the `"Downloading mods..."` UI (inside the `0x1401f7ce0` blob —
   split it by looking for function prologues around `0x140207209`).
4. Save-file **read** path: the `save.xml` functions `0x140277eb0`/`0x140278050`
   call the writer `0x1401f1320`; find their read counterpart (likely an
   `ifstream`/rapidxml sequence nearby) — coordinate with worker A to avoid
   duplication (A owns save write/serialize).
5. Check the multiplayer mod-file download messages
   (`c_network_message_client_to_server_request_mod_file_download`,
   `c_network_message_server_to_client_mod_file_download` RTTI) to decide
   K-vs-network-worker ownership before dissecting.
- Reuse `worker-K/scratch/r2_script*.txt` pattern for the next `aaa` runs;
  outputs are in `scratch/r2_clean.txt`, `r2_pdf_clean.txt`, `r2_pdf3_clean.txt`.

### Symbols/types written this session
- `symbols/SYMBOLS-K.txt`: entries for all functions above with confident
  evidence (addresses are function entries verified against r2 `afl`).
- `types/TYPES-K.h`: the two-slot thread-task vtables (`0x140b92528`,
  `0x140b0e630`) and the crash-singleton wide-path field offset observed in
  `0x1401d0870` (`this + 0x21cd10`).

## 2026-12-08 23:02 UTC — session 2 (resolver/VFS, save.xml read, tile loader, Steam UGC context)

### What I looked at this session
- Read prior K session (above) + checked other workers' PROGRESS files for overlap:
  G had already partially dissected `0x140182dd0`/`0x140183600`/`0x1401f1900`
  (PROGRESS-G 22:47/22:56) and F the Steam context pattern — re-verified everything
  below independently from a fresh r2 `aaa` run + raw bytes; where G and session 1
  disagreed, raw bytes win (see Corrections).
- Fresh r2 run (stdin script `worker-K/scratch/r2_script4.txt` → `r2_pdf4_clean.txt`,
  3m27s): `pdf`+`axt` for `0x140182dd0`, `0x140182d10`, `0x140182900`, `0x140183600`,
  `0x140183bc0`, `0x1401f1900`, `0x1401f1650`, `0x140277eb0`, `0x140278050`,
  `0x140278ba0`, `0x1406001a0`, `0x140566920`, `0x1402a9040`, `0x1402a9990`; `pd`
  windows at `0x140189400`, `0x140207180`, `0x1401fc770`; `axt` for
  `0x140b853f8`, `0x140b0b500`, global `0x140cef64f`, and the three network-mod/UGC
  RTTI TypeDescriptors. Plus targeted `objdump -d` slices (Steam context call sites,
  `0x140189570` region, `0x1401f7160`/`0x1401f7560`) and python PE byte reads for
  mode strings / context-initializer qwords. Binary sha256 unchanged
  (`d854d698…c86e0`). First r2 attempt failed (`r2 -i` → "Not running text files");
  feeding the script on stdin works — recorded so next session doesn't retry `-i`.

### Corrections to session 1 (verified from raw bytes this session)
- **fopen modes are `"w"`/`"r"`, not `"wb"`/`"rb"`.** Bytes at `0x140b85100` are
  `77 00 62 00 00…` and at `0x140b8511c` are `72 00 62 00 00…` — as narrow strings
  passed to `fopen_s` (`0x1409afc4c(rcx=&FILE**, rdx=path, r8=mode)`, checked at
  `0x1401f1568`/`0x1401f1b0a`) that is `"w"` / `"r"`. r2 annotates these addresses
  `"wb"`/`"rb"` (wide-string reading) — that annotation is wrong for these call
  sites. The genuinely-binary literal `"rb"` (`72 62 00`) lives at `0x140ae21a8`
  and is used by the VFS family (`0x140182d10`, `0x140182dd0` probe, `0x140183350`).
  So: `0x1401f1320` writes in **text mode**, `0x1401f1900`/`0x1401f0220` read in
  **text mode**, the `0x140182dd0`-family reads/writes binary. (Worker G arrived
  at the same correction; confirmed independently here.)
- `0x140183350` is an **existence check returning 0 = exists, 1 = missing** (not
  an opener returning a handle/bool-success): fopen+fclose on success, and a
  caller proves the convention — `0x140278d5d` `sete bl` after `test eax,eax`.
- The `0x140566ac0` reset loop is **24** sub-objects (offsets `+0x10…+0x240`,
  stride `0x18`), not 16.
- The 68 KB r2 blob `0x1401f7ce0` around `"Downloading mods..."` (`0x140207209`)
  and the vehicle-not-found string (`0x1401fc7d2`) is a **localization-string
  registration table** (repeated `lea r8,str; mov edx,id; call 0x1401f7b30;
  call 0x1401f7a20` — ids 2509 and 753 respectively), not workshop-download UI
  logic. The download UI must look strings up by numeric id elsewhere.
- Session 1 finding 4's "save counterpart not in this helper": found — the
  `save.xml` **reader** is `0x140278050` (below), via `0x1401f1900`.

### Concrete findings

1. **VFS path resolver `0x140182dd0` (1403 B, 37 call sites)** —
   `resolve_vfs_path(uint8 type /*cl*/, const k_string16 *in /*rdx, r12*/,
   k_string16 *out /*r8, rbx*/)`; type dispatch is a compare chain at
   `0x140182e00–0x140182e2a`:
   - type 0 → `0x1401831eb`: out = `"system/"` (`0x140b85160`) + in.
   - type 1 → `0x140183113`: out = `"rom/"` (`0x140b85140`) + in.
   - type 2 or 3 → `0x1401830e0`: out = verbatim copy of in (allocates
     `[in+0xc]` capacity, `memcpy` of `[in+8]` length).
   - type 5 → fall-through at `0x140182e30`: builds `"rom/"+in` as fallback out,
     then **mount probe**: for each entry of the mount ring (singleton
     `0x140182900`), builds `candidate = entry + "/" + in`
     (`0x140182f6c` `"/"` at `0x140b851a4`; memcpy sequence `0x140182f9b–0x140183028`),
     `fopen(candidate,"rb")` (`0x14018306b`), fclose on hit and copies candidate
     into out. Loop (`0x140182f30–0x1401830d5`, index `r15d` vs
     `[ring+0x10]` count) **does not break on a hit — every mount is probed and
     the last existing candidate wins** (hit path at `0x14018307d–0x1401830a1`
     falls into the same increment/loop tail at `0x1401830c0`). If the ring is
     empty (`cmp [rax+0x10],0; jbe 0x1401832d1` at `0x140182f1d`), the `rom/`
     fallback stands.
   - type 4 or >5 → jumps straight to the epilogue: out is left as the caller
     left it.
   - **All paths** end at `0x1401832d1`: `0x14017bcd0(out, &tmp, "\" /*0x140ae3210*/,
     "/" /*0x140b851a4*/)` — replaces `\` with `/` in the resolved path.
   - Perf: type 5 pays a full `rom/` string build (alloc+2 memcpys) that is
     usually discarded, plus one fopen+fclose per mount per resolution, even
     after a hit. Ring indexing uses `div [ring+0x8]` capacity per entry
     (`0x140182f40`).
2. **Mount ring singleton `0x140182900`** (112 B; 7 call sites: 3 in the resolver
   probe, plus `0x140297f3f`, `0x140600ca9`, `0x1408471fa`, `0x14086dbf9`):
   MSVC function-local static at `0x140cfed30` (TLS guard `0x140d00714`),
   zeroed as `{items+0, cap+8+head+0xc via one qword store at 0x14018293e,
   count+0x10}`. Entry stride `0x10` = a `k_string16` path. Who pushes mounts
   is still open (Next step 2).
3. **Read-whole-file (VFS/binary) `0x140182d10`** (181 B; only callers
   `0x140183600` ×2): `fopen(path,"rb")` (`0x140182d24`, true binary mode) →
   `fseek(END)`/`ftell` (`0x140182d43`/`0x140182d4b`, size kept in **32-bit**
   `edi`) → rewind (`0x140182d55`) → realloc-out-if-size-changed
   (aligned alloc `0x1409b6adc` align `0x10` at `0x140182d80`) → `fread`
   (`0x1409b09a8` at `0x140182d99`, **return value ignored**) → fclose.
   Returns `al=0` on success, `al=1` only on fopen failure (`0x140182db8`).
   Sharp edges: short read (truncated/concurrently-modified file) returns
   "success" with uninitialised tail bytes; `ftell==-1` (seek failure) becomes
   a ~4 GiB alloc + fread into it; an empty file is success with len 0.
4. **VFS read dispatcher `0x140183600`** (701 B; 13 call sites) +
   **copy-out wrapper `0x140183bc0`** (293 B; 26 call sites incl. tile loader
   `0x140566ac0` at `0x140566bdc`, shader/texture loaders, addon script paths):
   - `0x140183600(mgr /*rcx,rbx*/, uint8 type /*dl*/, k_string16 *in /*r8,rdi*/,
     k_data16 *out /*r9,r12*/)` returns `al`: **0 = success, 1 = fail**.
     Opens with the mount-ready gate (lock `0x14095e8d0` on mgr, spin-wait on
     condvar `mgr+0x50` via `0x14095ec38` while `[mgr+0x9c] != [mgr+0x98]`,
     `0x140183638–0x140183677`), then: types {0,1,5} (`0x1401836d5`) and
     {2,3} (`0x14018376d`) are **byte-identical duplicated bodies**
     (resolve via `0x140182dd0` + read via `0x140182d10`); **type 4 returns 0
     without reading anything** (`xor al,al` at `0x14018382d`); type >5 or
     empty in (`cmp [rdi+8],0` at `0x140183680`) returns 1. The input string
     is **destroyed on every path** (buffer freed, len zeroed at
     `0x140183824`/`0x14018386d`).
   - `0x140183bc0` copies `in` to a temp, calls `0x140183600`, and on success
     **memcpys the whole file again** into `*out` (`0x140183c65`, +1 alloc +
     NUL), frees temps, and also destroys the caller's `in`
     (`0x140183c93`/`0x140183cc7`). On failure `out` (r9) is untouched but
     `in` is still destroyed. Every read through this wrapper therefore copies
     the file bytes twice and allocates at least twice.
   - Existence sibling `0x140183350` (656 B, session 1) groups types
     {0,1,5}/{2,3} the same way but returns **0 = exists**; type 4/default
     return 1 with **no I/O at all** (shared epilogue `mov eax,1` at
     `0x14018359c`) — the opposite type-4 convention from `0x140183600`
     (success-noop). For type 5 an existence check costs **two opens of the
     same file** (probe inside `0x140182dd0` + fopen in `0x140183350`).
5. **User-folder read-whole-file `0x1401f1900`** (813 B; 31 xrefs / 30 call
   sites) — the parallel, non-VFS reader: `read_file_user_path(mgr, wide_rel,
   out /*r8→rsi*/, uint8 flag /*r9b→r13d*/)` returns `al=1` success / 0 fail
   (note inverted vs finding 3). Same mount-wait gate (`0x1401f194e–0x1401f199a`),
   then wide-path normalisation (flag≠0 branch at `0x1401f19c9` via
   `0x14017b5c0`/`0x14093b400`; flag==0 skips to `0x1401f1a1a`), resolved
   through `0x1401f43e0` (user Stormworks folder) at `0x1401f1a2a`, converted
   to narrow (`0x1408dcc90`/`0x14017b6b0`), opened with `fopen_s(...,"r")` —
   **text mode** (`0x1401f1afe` mode `0x140b8511c`, call `0x1401f1b0a`).
   Size via `fseek/ftell` into 32-bit `ebx` (`0x1401f1b35`), realloc-if-changed,
   then **`fread_s` (`0x1409b09c8` at `0x1401f1b97`, args buf/size/1/size/file —
   the `r8=1` is register reuse: `r12d` is set to 1 at `0x1401f1a06`/`0x1401f1a3f`
   on both normalisation paths) and the result IS checked**
   (`cmp eax,ebx; cmove r15d,r12d` at `0x1401f1ba0` — success value doubles as
   the fread element size). Divergences from `0x140182d10`: text mode vs
   binary; checked vs unchecked read; **empty file → false here**
   (`test ebx,ebx; je 0x1401f1ba9` skips the read, `r15b` still 0) vs success
   there; bool-polarity inverted. Wrapper `0x1401f1650` (152 B; callers
   `0x1405d3300`, `0x1405d6310`, `0x1405fcb80`) is the same copy-out pattern as
   `0x140183bc0`: read to temp, memcpy into `*out` + NUL, free temp, return bool
   (but does not destroy the input path).
6. **Save-file read path found: `0x140278050`** (665 B; sole caller
   `c_application::virtual_128` at `0x14089750f`) vs writer `0x140277eb0`
   (406 B; 26 call sites). Both take `(settings_obj /*rcx*/, mgr /*rdx*/)`
   and hard-code the relative name `"save.xml"` (`0x140b50438`):
   - Reader: `0x1401f1900(mgr, "save.xml", &buf, flag=0)` at `0x1402780f6`
     (text mode — appropriate for XML), copies the buffer into a string,
     calls defaults-init `0x140278840(obj)` **unconditionally** at
     `0x140278168`, then if the read failed (`test r12b; je 0x14027829f`) it
     **writes defaults back over save.xml** via `0x140277eb0`. If read ok but
     rapidxml parse fails (`0x140190790` at `0x14027818d` → `je 0x140278268`):
     defaults again + rewrite. If parse ok: `0x1408fd210` result compared
     against 4 / 1 (`0x1402781b1`/`0x1402781bf`) with a retry counter at
     `[obj+0x48]` (inc, `cmp 5` at `0x14027825a`) and version compares of
     `[obj+0x34/+0x38/+0x3c]` (`0x1402781e4–0x140278247`); several mismatch
     paths also call `0x140277eb0` to rewrite. Migration/defaults internals
     (`0x140278840`, `0x1408fd210`) not opened this session.
   - Writer: serialises via doc helpers (`0x140190570` dl=1, `0x1408fd210`,
     `0x14093c3b0` at `0x140277f2c`), copies bytes, calls
     `0x1401f1320(mgr, "save.xml", &data, flag=0)` at `0x140277fb5` and
     **ignores its return value** (no test after the call). This is the
     application-settings `save.xml`, not the in-game save (worker's A lane);
     K relevance is the read side + the silent overwrite-on-corrupt behaviour.
   - Related dual-path existence check in `0x140278ba0` (`.tsv` loader):
     if `[obj+0x170]==4` uses user-folder `0x1401f0220`, else VFS
     `0x140183350` with `dl=[obj+0x170]` (`0x140278d48`), `sete` on its
     0=exists return. Type 4 = "user folder" is thus a cross-cutting
     convention (cf. G's `0x1405d3300` branch: type 4 → `0x1401f1650`).
7. **Pseudo-data tile loader completed.** `0x140566920` (tile clear, callers
   `0x140565160`/`0x140566ac0`/`0x140566fd0`) frees the two buffer/len pairs
   at tile `+0x258/+0x260` and `+0x268/+0x270` (conditional on len `edi`
   mismatch) and resets the same 24 sub-objects (`+0x10…+0x240` stride `0x18`)
   via `0x14089da60` that `0x140566ac0` resets via `0x14091aa00` at its
   `0x140566c37` merge point. After the XML phase, `0x140566ac0` runs two
   indexed loops (`0x140566d53`, `0x140566d80`):
   `idx = ([tile+0x34]+i) % [tile+0x30]`, elem = `[[tile+0x28]+idx*8]`, call
   `0x1402a9040`; and the `+0x48/+0x4c/+0x50`/`+0x40` twin calling
   `0x1402a9990`. Both callees read a per-element file through the VFS
   (`0x140194070` → `0x140183600`, at `0x1402a90a4`/`0x1402a9a49`) and build
   physics objects (`0x1402a9040`: `mm_physics_scene_object_convex_mesh`
   vtable `0x140b5efb8`; `0x1402a9990`: `mm_physics_scene_object_triangle_mesh`
   vtable `0x140b764a8`, ring grow via `0x1408e2260` at `0x1402a9b63`).
   The binary side-file phase is gated by global byte `0x140cef64f`
   (`cmp byte [0x140cef64f],0; je 0x140566f91` at `0x140566daa`) — a flag read
   at ~300 sites across vehicle-component virtuals, written at
   `0x140846575` (=1), `0x14084cb40` (=1, game state), menu states
   (`0x14083a843`, `0x14083f225`, `0x14084428d`), tile editor
   (`0x14088f9df`), and cleared at `0x1402401a1`. Its neighbour `0x140cef64e`
   is worker A's online toggle; semantics of `…64f` itself not proven —
   recorded as an unnamed global flag (see TYPES-K). Latent bug candidate:
   both loops `div` by `[tile+0x30]`/`[tile+0x48]` guarded only by the count
   fields `[tile+0x38]`/`[tile+0x50]` — a zero dimension with nonzero count
   divides by zero.
8. **Steam UGC context pinned: global `0x140cc5690`.** Its first qword is the
   context initializer `0x1401895d0` (40 B stub: `GetHSteamUser` +
   `FindOrCreateUserInterface(user, "STEAMUGC_INTERFACE_VERSION017" @
   0x140b853f8)` at `0x1401895e1`, stores interface at `[ctx+0]`; neighbours
   confirm the pattern: `0x140189570` = STEAMAPPS…008 @ `0x140b85300`,
   `0x1401895a0` = SteamController008 @ `0x140b85440`, `0x140189600` =
   SteamNetworkingMessages002). 45 `lea rcx,[0x140cc5690]` sites in clusters:
   `0x1401c37xx`, `0x1401f73xx–0x1401f76xx`, `0x140393xxx`, `0x1405d70xx`,
   `0x1405fa6xx–0x1405fa9xx`, `0x14060027c`, `0x1406221c8`, `0x1406253xx`,
   `0x1406299bb`, `0x1406349xx`, `0x140665xxx`, `0x1406fa725`, `0x1407c5f5e`,
   `0x140825fe0`, `0x1408439ca` (objdump grep this session).
   - `0x1401f7560` (UGC query create+send; called from `0x1406001a0`):
     copies a filter ring into `obj+0x48` via `0x1401f7160`; query-type
     `r12d = [filter+0x18]!=0 ? 6 : 0`; fetches UGC iface + vtable slot 0
     (`0x1401f75ba`), two other Steam contexts' slot-9 calls
     (`0x140cc5660` at `0x1401f75d0`/`0x1401f75e8`) and a `0x140cc56c8` call
     whose out-struct field `[rsp+0xc0]` becomes a stack arg; creates the
     query via **UGC vtable+0x00** (`call *rbp` at `0x1401f7637`, handle →
     `[rbx+0x38]`, `-1` = invalid → callback invoked with a zeroed struct at
     `0x1401f76f2`); if filter byte `[filter+0x1c]==0`, per-entry loop calls
     **UGC vtable+0xa0** (slot 20) with (handle, entry string ptr) —
     re-running `SteamInternal_ContextInit(0x140cc5690)` **per entry**
     (`0x1401f766d`); then **vtable+0x20** (slot 4) with the handle
     (`0x1401f76a8`, nonzero → success tail at `0x1401f7740`, not opened);
     on zero, releases via **vtable+0x98** (slot 19) and resets handle to
     -1 (`0x1401f76d5`). Slot identities beyond "slot 19 = release-handle-a
     qword" are **not** proven from the binary alone — do not cite SteamAPI
     names for slots 0/4/20 yet.
   - `0x1406001a0` (workshop refresh; callers: menu `virtual_40`
     `0x14083f803`, `virtual_176` `0x140840d53`, `0x14070651d`,
     `0x14083e24e`): if `[rdi+0xc8] != -1`, releases that stored handle via
     UGC vtable+0x98 (`0x140600296`) and resets it to -1; builds a query
     object on stack (`"Mod"` string etc.), registers it via
     `0x1401f7160` + `0x1401f7560(..., callback=0x1405fa8f0)`; if its flag
     byte arg is set, scans `"data/mods"` (`0x140ba55b8`) via
     `0x140601630` at `0x140600363`. Actual download-state polling
     (`GetItemState`/`DownloadItem`-style) was not in the slices read —
     remaining `0x140cc5690` clusters above are the hunting ground.
   - RTTI TypeDescriptor `axt` for `c_network_message_*_mod_file_download`
     (`0x140cd30e0`/`0x140ce3ab0`) and the UGC-query `CCallResult`
     (`0x140cda340`) returned **no xrefs** in r2 this session (TD-only
     references don't resolve that way) — ownership question from session 1
     stays open; worker A has already mapped these envelope types 0xf/0x10
     in PROGRESS-A, so K should not duplicate without coordinating.

### Proposed fixes (write-ups only — nothing applied, per GOAL.md)
1. **Type-5 mount probe: stop at first hit + skip the `rom/` pre-build**
   (`0x140182dd0` loop `0x140182f30–0x1401830d5`). Evidence above shows every
   mount is fopen-probed per resolution and the last hit wins; a first-hit
   break (keeping the `rom/` fallback only when no mount hits) cuts N−1
   opens per asset resolve on the shader/texture/tile streaming path, and
   resolving without building the fallback string saves 2 allocs+memcpys.
   Risk: if mount order intentionally encodes override priority where later
   mounts must shadow earlier ones, first-hit changes which file loads —
   check mount registration order (Next step 2) before applying.
   Companion: have the resolver hand back the already-open `FILE*` from the
   probe so `0x140183600`/`0x140183350` don't reopen the same path (today:
   probe-open + read-open, or probe-open + exists-open, per call).
2. **Check the read in `0x140182d10`** — honour `fread`'s return (as
   `0x1401f1900` already does with `fread_s`), check `fseek`/`ftell` failure
   before using the size as an allocation length, and move to 64-bit
   seek/tell + `size_t` lengths. Why: today a truncated or concurrently
   rewritten workshop file yields "success" with uninitialised bytes fed to
   rapidxml/physics parsers, and a seek failure turns into a ~4 GiB alloc.
   Risk: low; callers already handle the `al=1` failure return.
3. **Binary data through the text-mode reader** — `0x1401f1900` opens with
   `"r"` (`0x1401f1afe`) yet the tile loader feeds it a binary side-file
   (`0x140566ded`, gated by `0x140cef64f`). In MSVC text mode, CRLF pairs are
   translated on read and the byte count then disagrees with the
   `ftell`-derived size that `fread_s` is asked for (`0x1401f1ba0` equality
   check), so a binary blob containing `0D 0A` (or a `1A` byte) can make the
   whole read report failure and the side-file is silently dropped. Proposed:
   add a binary/text parameter (or a `"rb"` twin) and use binary for the tile
   side-file and any other non-XML caller; keep `"r"` only for known-text
   callers (save.xml, script.lua, playlist.xml). Symmetrically audit
   `0x1401f1320`'s `"w"` for binary writers. Risk: XML readers relying on
   CRLF translation — rapidxml tolerates either, but verify per caller.
4. **Guard the tile-loop divisors** (`0x140566ac0` at `0x140566d5a` /
   `0x140566d87`): skip each loop when `[tile+0x30]`/`[tile+0x48]` is 0, not
   only when the count is 0. Prevents a divide-by-zero crash on a malformed
   or partially-parsed tile descriptor. Risk: none (zero dimension has no
   valid elements to spawn).
5. **Don't overwrite a corrupt `save.xml` without a backup** (`0x140278050`
   failure paths `0x140278268`/`0x14027829f` call `0x140277eb0` which writes
   defaults over the file; `0x140277eb0` also ignores the writer's return).
   Proposed: rename the unreadable file to `save.xml.bak` before rewriting
   defaults, and surface/log write failure. Why: a transient read failure
   (e.g. finding 3's short read, or an empty file) currently destroys the
   user's settings save permanently. Risk: low; `.bak` is inert to the loader.
6. **Drop the redundant copy in `0x140183bc0`/`0x1401f1650`** — move the
   read buffer into `*out` instead of alloc+memcpy of the entire file.
   Saves one full copy + one alloc per VFS/user read on hot paths (26 + 3
   call sites). Risk: callers must not retain the temp; both wrappers
   already free it immediately, so a move is behaviour-identical.

### Exact next step for the following session
1. **UGC download polling hunt:** `objdump -d` slices around the remaining
   `0x140cc5690` clusters (`0x1401c37xx`, `0x14039339d`/`0x140393a44`,
   `0x1405d7051`, callback `0x1405fa8f0` region `0x1405fa6xx`, `0x1406221c8`,
   `0x1406253e0`, `0x1406299bb`, `0x140634917`, `0x14066439d`, `0x1406fa725`,
   `0x1407c5f5e`, `0x140825fe0`, `0x1408439ca`): record vtable offsets + arg
   shapes (handle/item-id in, out params) to identify download-state calls
   by evidence, not by SteamAPI-name guessing. Also finish `0x1401f7560`'s
   success tail at `0x1401f7740` (what `[obj+0x20]` receives).
2. **Mount registration:** grep objdump for `0x140cfed30` writers (callers of
   `0x140182900` at `0x140600ca9`/`0x140846630`/`0x14086dbf9` are suspects) —
   establish push order to judge finding 1's last-hit-wins semantics and
   whether workshop folders are mounts or `data/mods` files.
3. **Name global `0x140cef64f`:** read its writers (`0x140846300`@`0x140846575`,
   `0x14084cb40`, menu `0x14083a843`/`0x14083f225`/`0x14084428d`) to pin the
   dil/bl source; then the tile side-file's role when it is 0.
4. **Save-read internals:** `0x140278840` (defaults) + `0x1408fd210`
   (version/result codes 1/4/5-loop) in `0x140278050`; coordinate with A on
   `0x1401f1320`'s `r9` flag semantics. Also the `0x1401f1900` flag!=0
   normalisation branch (`0x14093b400`) signature.
5. **Network mod-file download ownership:** locate vtables for
   `c_network_message_client_to_server_request_mod_file_download` /
   `..._server_to_client_...` by scanning `.rdata` for COL structures
   pointing at the TypeDescriptors (`0x140cd30e0`/`0x140ce3ab0`) in python —
   r2 `axt` on the TDs found nothing. Cross-check PROGRESS-A's envelope
   mapping (types 0xf/0x10) before dissecting; likely F/A territory, K only
   needs the file-write endpoint (where downloaded bytes land on disk).
6. Reuse `scratch/r2_script4.txt` pattern (stdin-fed `aaa`); this session's
   outputs: `scratch/r2_pdf4_raw.txt`, `scratch/r2_pdf4_clean.txt`.

### Symbols/types written this session
- `symbols/SYMBOLS-K.txt`: corrected lines (last-wins) for `0x1401f1320`
  (mode `"w"`), `0x1401f0220` (mode `"r"`), `0x140183350` (exists-check,
  0 = exists, destroys input); new entries for `0x140182dd0`, `0x140182d10`,
  `0x140182900`, `0x140183600`, `0x140183bc0`, `0x1401f1900`, `0x1401f1650`,
  `0x140277eb0`, `0x140278050`, `0x140278ba0`, `0x140566920`, `0x1402a9040`,
  `0x1402a9990`, `0x1401895d0`, `0x1401f7560`, `0x1406001a0`, plus data labels
  for the UGC context (`0x140cc5690`), mount ring (`0x140cfed30`) and flag
  byte (`0x140cef64f`.
- `types/TYPES-K.h`: `k_string16` (buf/len/cap — the resolver family's string
  type), `k_mount_ring` (singleton `0x140cfed30`), `k_vfs_manager`
  (mutex+0x00/condvar+0x50/gen+0x98/waiters+0x9c as observed), and a note on
  the `0x140cef64f` flag byte (writers listed, semantics unproven).

## 2026-12-08 23:10 UTC — session 3 (mount registration, UGC slots/download hunt, cef64f named, save.xml internals)

### What I looked at this session
- Read FOCUS.md, canonical PROGRESS-K sessions 1–2, GOAL.md, prior analysis.
  Checked overlap: REJECTED.txt clean for K lines; CONFLICTS.md has no K
  addresses; overrides.txt settles cef64f tick semantics (see finding 4).
  Worker A owns 0x140846300/0x14023ff80/0x14084c850 and envelope types
  0xf/0x10; worker C owns 0x140846630 (type-16 mod staging); worker D owns
  0x1402782f0 settings_load_config — coordinated below, not duplicated.
- Methods: python PE scans (`worker-K/scratch/scan_k3.py` →
  `scan_k3_out.txt`: RIP-relative reference census for 0x140cc5690 /
  0x140cfed30 / 0x140cef64e/f + RTTI COL scan; `slices_ugc_k3.py` →
  `s3_calls_lits.txt`: E8/E9 direct-call census + literal reads) and objdump
  slices (`s3_mountcluster.txt`, `s3_slices.txt`, `s3_ugc.txt`,
  `s3_mountcallers.txt`, `s3_save_reader.txt`, `s3_ugc_dispatch.txt`).
  A fresh r2 `aaa` run (stdin script `scratch/r2_script5.txt`, launched
  23:04 UTC) completed at 23:10 (exit 0, `scratch/r2_pdf5_clean.txt`,
  3582 lines) and was cross-checked against the objdump/python evidence:
  axt for `0x140182970` = exactly the 4 E8 sites found by byte census;
  sizes match (push `0x140182970`, `0x140182b90` 382 B, `0x140600c70`
  906 B, `0x140278840` 426 B, `0x1408fd210` 417 B with tail-call to
  `0x1402782f0` at `0x1408fd39d`); `0x140600c70` callers are
  `c_application_state_menu::virtual_176` (840dc9/841126) and
  `0x140182b90`'s sole caller is the same virtual_176 at `0x140845251`;
  r2 created no function at `0x1405fa8f0` (data-only lea xrefs from
  `0x1405fa740` in fcn.1405fa570 and `0x1406002e9` — entry evidence is
  objdump prologue + lea targets). One new detail from the r2 pd window:
  the serializer tail at `0x140297f34` passes field-name strings
  `"mod_path"` (`0x140b5cbb0`) and `"active_mods"` (`0x140b5cbe8`), i.e.
  the cfg+0xd8 ring rebuilt into mounts is the active_mods list.
  Binary sha256 unchanged (`d854d698…c86e0`).

### Corrections to earlier sessions (verified from raw bytes/instructions)
- **Session-2 RTTI TypeDescriptor addresses were wrong.** `0x140cd30e0` /
  `0x140ce3ab0` / `0x140cda340` are TypeDescriptors of unrelated classes
  (python read of name at TD+0x10). Correct TDs by string file offsets
  `0xcd18e0`/`0xce22b0`/`0xcd8b40`: c2s mod-file-download TD
  `0x140cd38d0`, s2c TD `0x140ce42a0`, UGC CCallResult TD `0x140cdab30`.
  COL scan (signature==1, self-RVA match): COLs `0x140bd0078`,
  `0x140bedaa8`, `0x140bca0e8` — and **no vtable qword (COL−8) exists
  anywhere in the image for any of the three**: plain non-polymorphic
  structs, factory-constructed (consistent with worker A's outer types
  0xf/0x10). Session-2 next-step 5's COL hunt is therefore closed as
  "no vtable to dissect"; the MP mod-file disk-write endpoint was not in
  any slice read this session (A-lane applier territory).
- **Session-2 finding 6 misattributed a compare.** In reader `0x140278050`
  the call to `0x1408fd210` at `0x1402781a9` has its return **ignored**;
  the next instruction loads `[obj+0x48]` (at `0x1402781ae`) which is then
  compared against 4/1. That field is populated by `0x1402782f0`
  (settings_load_config, worker D), tail-called from inside `0x1408fd210`
  at `0x1408fd39d` — see finding 6.
- **Session-2 finding 5 flag grouping was imprecise.** In `0x1401f1900`:
  `test r13b` at `0x1401f19c4`; flag≠0 falls into `0x1401f19c9` which only
  converts narrow→wide (`0x14017b5c0`) and uses the path as-is (full
  path); flag==0 (`je 0x1401f1a1a`) converts, gets the user-folder base
  via `0x1401f43e0` (`0x1401f1a2a`) and concatenates base+rel via
  `0x14093b400` (`0x1401f1a3a`) — the concat is in the flag==0 branch, not
  the flag≠0 branch. `0x14017b5c0` = narrow `k_string16` → wide convert
  (strlen loop `0x14017b610`, convert call `0x1408ed7f0` at `0x14017b625`,
  returns out in rax). `0x14093b400` = MSVC wstring concat-move (SSO cap 7
  at +0x18). **Writer `0x1401f1320` has the identical convention**
  (`test r12b` at `0x1401f13d4`; flag≠0 convert-only at `0x1401f13dd`,
  flag==0 convert+base+concat at `0x1401f1420/0x1401f142c/0x1401f143c`) —
  this closes session-2 next-step 4's coordination with worker A.
  Tile side-file call site passes `xor r9d,r9d` (flag==0, relative) at
  `0x140566ddf`.
- **Session-1 `0x1401f43e0` prototype `(out, rel)` is now doubtful**: at
  call sites `0x140600d1d`, `0x1401f1225`, `0x1401f142c` only `rcx` (out)
  is freshly set; `rdx` holds no deliberate rel pointer. Treat
  `0x1401f43e0` as a base-folder getter (out only) pending recheck — the
  base+rel join demonstrably happens in callers via `0x14093b400`.
- **cef64f writer instruction starts** are `0x14083f225`, `0x14084428d`,
  `0x14088f9df` (session 2 listed +1 interior offsets), plus a missed
  writer at `0x14084434a` (`mov [cef64f],dil` paired with `cef64e=1` at
  `0x140844351`).
- **Getter-based mount census undercounts**: the compiler inlined
  singleton-init + ring iteration at `0x14046ec11`, `0x14046fbb5`,
  `0x1408372f1`, `0x140852622` (zero-store), `0x140852a93` (python
  RIP-relative scan; double-counted interior offsets removed). E.g.
  `0x140837280` region appends `", "` (bytes at `0x140b84bb4`) +
  mount basename (after last `/`/`\`, scan at `0x1408373d6`) per entry
  and formats the count with `"%u"` (`0x140b915f8`) — a debug/status
  string, read-only.
- Worker C's type-16 note says push `0x140182970` is called twice in
  `0x140846630`; an exhaustive E8/E9 rel32 census finds **exactly 4 call
  sites binary-wide** (`0x140297f74`, `0x140600d98`, `0x140600f3c`,
  `0x140846cb1`) — one in that function. No second rel32 call exists.

### Concrete findings

1. **Mount push found: `0x140182970`** (objdump `0x140182970–0x140182b83`,
   between getter `0x140182900` and `0x140182b90`). `push_mount(path)`:
   inlined singleton init, then dedup scan `idx=(head+i)%cap`
   (`divl [0x140cfed38]` at `0x140182a5c`); len-equal + memcmp-equal
   (`0x1409a1850` at `0x140182a81`) → **return without pushing or
   reordering**. Else grow to `max(32, 2*cap)` via `0x1408e14a0` at
   `0x140182afc` iff count==cap, `count++`, append copy at
   `(head+count−1)%cap` (`0x140182b1b`), string-init/copy via
   `0x14017b550`/`0x14017ca10`/`0x1409a1120`. Consequences for session-2
   finding 1: probe order is oldest→newest and last-hit-wins, so the
   **most recently first-registered** mount wins; re-registering an
   identical path does not refresh its priority.
   Helpers: ring clear `0x1408db930` (free entry bufs, free items,
   zero items/cap/head/count) and slot push `0x1408db9c0` (grow
   max(32,2·cap), count++, return new slot) — both used by rebuild code.
2. **Mount registration endpoints** (the 4 push sites):
   - `0x140600c70` `rebuild_mount_ring_from_mod_entries(obj, caller_ring)`
     (callers `0x140840dc9`, `0x140841126`): clears caller ring
     (`0x140600ca4`) and global ring (getter `0x140600ca9`, clear
     `0x140600cb1`). Loop 1 over list at `[obj+0x128]→+0x90→+0x90`
     (skip entry byte+0xf0==0): mount = user-folder base (`0x1401f43e0`
     at `0x140600d1d`, converted `0x14017c4b0`) + entry string
     (+0xa8/+0xb0), pushed at `0x140600d98` and copied into caller ring
     via slot push at `0x140600e54`. Loop 2 over list at `+0x98→+0x90`:
     entry+0xa8 pushed **verbatim** at `0x140600f3c` (already-resolved
     paths — workshop install folders) + caller-ring copy. So workshop
     folders **are** mounts, registered after local/user entries and
     therefore winning type-5 resolution (finding 1).
   - Serializer tail block `0x140297840–0x140297fa1` (entry after int3
     pad; reached by call `0x1409277bd` and tail jmps `0x1409276f1`,
     `0x14092785c` — shared-tail caveat recorded in SYMBOLS-K): registers
     field descriptors into singleton `0x140296940()+0x48`, clears cfg
     rings at +0xd8/+0xf0/+0x128, (de)serializes fields, then if
     `[ctx+0x24]==0` clears the global ring (`0x140297f47`) and pushes
     each cfg+0xd8 ring entry verbatim (`0x140297f74` loop
     `0x140297f60–81`). Likely worker-A config object; K endpoint only.
   - `0x140846cb1` inside `0x140846630` (worker C's
     `c_application_state_menu::process_pending_messages`, type-16 mod
     staging: builds `"working"`+prefix+`"/mods_temp/"`+path and pushes);
     same function's tail at `0x1408471fa` also getter+clear+rebuilds
     from the +0xd8 ring of the queue object at `[ctx+0x408]`.
   - Startup build in the `0x140845251` region (giant state-init
     function): `0x140182b90` user folder + `"data/mods/"`
     (`0x140b155b8`, len 10) + entry path — local mods folder mounts.
   - `0x140182b90` itself: `SHGetFolderPathA` (IAT `0x140a97878`) with
     csidl `0x801a` (= CSIDL_APPDATA|CSIDL_FLAG_CREATE) at `0x140182bd5`
     into a `0x801a` buffer, appends narrow `"/Stormworks/"`
     (`0x140b850c8`) via `0x14017b9a0` at `0x140182c7a`; failure →
     empty string (byte at `0x140ae18ee` is NUL). Sole caller
     `0x140845251`. This is the narrow twin of `0x1401f43e0`.
3. **UGC vtable slot map (evidence shapes only; SteamAPI names not
   claimed)** — interface from ctx `0x140cc5690`, fetched via
   `SteamInternal_ContextInit` (`0x140a97be8`) at **every** call site:
   `+0x00` create query (multi-arg incl. query-type 0/6 at `0x1401f7560`)
   → handle at `[obj+0x38]`; `+0x20` send (handle) → APICall;
   `+0x28` get-result-entry (handle, index, out entry stride 0x2630) at
   `0x1401f73d2`; `+0x98` release-handle (handle) at 13 sites incl.
   `0x140600296`, `0x1401f74e8`, `0x1401f7537`; `+0xa0` per-filter-string
   setter (handle, char*) at `0x1401f766d`; `+0x240` flags query
   (published_id) → al, game proceeds iff bit `0x04` set
   (`test $4,%al` then `jbe` skip, 7 identical sites: `0x1403941d9`,
   `0x1405d7199`, `0x1406253f6`, `0x140634bc7`, `0x1406649d6`,
   `0x1406fb377`, `0x1405fa986`); `+0x248` install-info (published_id,
   out-size, folder buf, stack size `0x200`, out-timestamp) at e.g.
   `0x140394238`, `0x1405fa9e6`. Do not map bit 0x04 to a Steamworks
   enum name from memory: in this build it is the gate that decides
   "fetch the install folder and use it as the on-disk path".
   `+0x148` (edx=571490 `0x8bea2`, r8=0) → APICall registered as
   CCallResult with completion thunk `0x1401c36f0` (copies 0x18-byte
   result, sets [obj+0x28]=1, [obj+0x29]=failed): helper `0x1401c3730`
   plus inlines at `0x1407c5f79`, `0x140825ffb`, `0x1408439ec` (alloc
   0x48 obj, vtable `0x140b718c8`, field+0xc=`0xd4b`). `+0x150`
   (571490, ptr) → handle used by `+0x158`/`+0x160`/`+0x178` calls in
   `0x1401c37b0` (near Steam cleanup `0x1401c3660`); identities of
   slots 0x148–0x178 unproven, shapes recorded in SYMBOLS-K.
4. **UGC query lifecycle completed.** `0x1401f7560` success tail
   `0x1401f7740`: unregister old APICall (`[obj+0x20]`, call
   `0x140a97bf0` at `0x1401f774d`), store send handle `[obj+0x20]`,
   self `[obj+0x28]`, completion fn `[obj+0x30]=0x1401f7320`,
   `SteamAPI_RegisterCallResult` (`0x140a97bc8`) at `0x1401f776d`, then
   tail-jmp ring-clear of the copied filter ring at `[obj+0x48]`.
   Dispatcher `0x1401f7320` (args: query obj, result ptr, failed byte):
   failure if failed≠0 or `[result+8]!=1` → release handle via
   `+0x98` (`0x1401f7537`), no callback. Success: loop index over
   `[result+0xc]`, `+0x28` fills local 0x2630-stride entries; entries
   with dword+0xc==0 optionally tag-filtered via `0x1401f7780` (split
   entry string at +0x1ffb by `","` (`0x140ae0b70`), lowercase-compare
   against query filter ring at `[query+0x48]`; only when
   `[query+0x64]!=0`). **Pagination**: if result count ==50
   (`cmp $0x32` at `0x1401f741a`), increment `[query+0x40]` page
   counter and re-issue via `0x1401f7160`+`0x1401f7560` at
   `0x1401f7459/0x1401f7470` (handle not released); else release handle
   (`+0x98` at `0x1401f74e8`, `[query+0x38]=-1`). Finally invoke user
   callback `call *rax` at `0x1401f7501` with `rax=[query+0]` (fn ptr),
   `rdx=[query+8]` (dst), `rcx=&local ring`. User callback
   `0x1405fa8f0` (registered by lea at `0x1405fa740` and `0x1406002e9`)
   loops the result ring: for bit2-set entries, `+0x248` folder is
   copied into a new stride-0x70 slot in ring at `dst+0xf8`
   (slot-push helper `0x1408e3d50` at `0x1405faaa4`); on exit if
   `[dst+0xc8]==-1` clears byte `[dst+0x160]` (`0x1405facf9`) — same
   +0xc8 handle field `0x1406001a0` releases. **No download-trigger
   call exists in any cc5690 cluster window read**: the only slots used
   are those in finding 3; all binary-wide `call [rax+0x250]` sites
   (5) checked are other interfaces (e.g. physics virtual at
   `0x1405d807d`, other Steam interface at `0x1401bd71b`). The game
   relies on Steam auto-download + state/install polling via repeated
   refresh (`0x1406001a0` et al.), not an explicit DownloadItem-style
   call. Perf note: `SteamInternal_ContextInit` is re-run before every
   single slot call, including per-entry in the `+0xa0` setter loop
   (`0x1401f766d`) and twice per item in each `+0x240/+0x248` pair.
5. **`0x140cef64f` named `game_session_active_flag`** (SYMBOLS-K
   correction line; TYPES-K note updated). Writers: =1 imm at
   `0x140846575` (host start `0x140846300`, paired `cef64e=r12b`) and
   `0x14084cb40` (restart in `0x14084c850`, only when
   `[ctx+0xce390]!=bpl` at `0x14084cb30`, paired `cef64e=bpl`); =0 via
   `bl` (xor ebx at `0x14083a826`) at menu init `0x14083a843` (both
   bytes 0) and imm 0 at teardown tail `0x1402401a1` (`0x14023ff80`);
   `dil` stores at `0x14083f225`/`0x14084428d`/`0x14084434a` (all paired
   with `cef64e=1` imm) and tile editor `0x14088f9df` (paired
   `cef64e=0`) — the dil source values were **not** traced this session
   (recorded honestly; likely 0, unproven). This matches overrides.txt
   tick semantics (clear=menu `network_session_tick`, set=in-game
   fixed-step). K consequence: tile-loader binary side-file phase
   (`0x140566daa` gate) runs only in an active game session, not in
   menu/preview states.
6. **save.xml read internals completed** (full objdump of reader +
   defaults; deserializer is worker D's `0x1402782f0`):
   - Defaults `0x140278840` (425 B): [obj+0] flags clear bits0–1 set
     bit2; floats +0x14/+0x18/+0x1c/+0x20/+0x24 =1.0f (D's volumes),
     +0x2c=0.1f, +0x30=1.0f; byte +0x28=1, +0x44=1; word +0x06=0x0101;
     ints +0x34/+0x38/+0x3c=70, [obj+0x48]=5, [obj+0x170]=1 (source
     type), +0x08/+0x0c=1, +0x40/+0xd0/+0x168=0; strings +0x50/+0x160
     emptied; then compacts a 0x87-entry stride-0x58 table in the
     `0x14021abb0` singleton (loop `0x140278960`) and copies a string
     from builder `0x1402789f0` into obj+0x60. Layout in TYPES-K
     (`k_save_xml_settings_obj`, tail beyond D's audio map).
   - Reader flow: read (flag=0) → copy to string → defaults
     **unconditionally** (`0x140278168`) → read-fail: write defaults
     (`0x14027829f`, defaults already applied, no second call) →
     parse (`0x140190570`/`0x140190790`) fail: defaults again + write
     (`0x140278268`) → `0x1408fd210` find/create `"save_data"` node
     (`0x140b50380`) + deserialize via `0x1402782f0` → switch on
     `[obj+0x48]`: >4 → clamp section; ==2 → `[obj+0]|=4` then inc-loop
     (`0x14027824f`); ==3 → inc-loop (`0x140278252`); other ≤4 →
     defaults+rewrite (`0x1402781cb`). Byte trace: the inc-loop exits
     to clamp only at ≥5 (`0x14027825a`), but the in-loop recheck at
     `0x1402781b6` sends 2→3→4→defaults+rewrite, so values 2/3 end in
     defaults+rewrite (the ≥5 exit is unreachable from 2/3 given only
     the inc modifies the field) — recorded as observed control flow,
     migration intent not claimed. Clamp section: ints
     +0x34/+0x38/+0x3c clamped to [60,110] (`0x1402781db–0x140278220`);
     float [obj+0x40] zeroed unless exactly 60.0f/120.0f/180.0f
     (consts `0x140bb4be8/bb4c30/bb4c58`, checks `0x140278223–249`).
     `0x1408fd210` is a generic find-or-create-node helper (doc flag
     byte+0x498 selects search vs create; sibling clone `0x1408fd3c0`
     uses `"editor_preferences"`).
7. **Tile side-file post-read** (`0x140566ded` read, flag=0): on
   success the loader scans the buffer for the first NUL
   (`0x140566e10` loop), builds a string view of the buffer
   (`0x1401889c0` at `0x140566ecd`), memcmps its first token against
   the string at `[r12]` (len `[r12+8]`, `0x1409a1850` at
   `0x140566eec`); only on match (and len≠0, len≠stored) copies the
   **whole buffer** (original stat length) into tile+0x268/+0x270
   (alloc `0x1409b6adc` align 0x10 `0x140566f33`, memcpy
   `0x140566f58`). Content is thus text-token-gated, not opaque
   binary — but the read itself still goes through text-mode
   `0x1401f1900` whose `fread_s` exact-length check fails if the file
   contains CRLF pairs or 0x1A, silently dropping the side-file.

### Proposed fixes (write-ups only — nothing applied, per GOAL.md)
1. **Mount probe: reverse the walk, then break at first hit**
   (amends session-2 fix 1). Session-2's "stop at first hit" as stated
   would invert priority: registration order is local list A first,
   workshop list B later (`0x140600c70`), serializer ring verbatim
   (`0x140297840`), and the resolver's last-hit-wins gives workshop
   mounts precedence by design. Walking mounts newest-first and
   breaking at the first hit preserves the exact winner while cutting
   the remaining probes (today: 1 fopen+fclose per mount per type-5
   resolve, even after a hit, `0x140182f30–0x1401830d5`), and skipping
   the discarded `rom/` pre-build saves 2 allocs+memcpys per resolve.
   Companion (unchanged): hand the probe's open `FILE*` to the reader
   instead of reopening. Note dedup-no-reorder (finding 1) when
   reasoning about priority after re-registration.
2. **Hoist `SteamInternal_ContextInit` out of UGC loops** — fetch the
   `0x140cc5690` interface once per function instead of before every
   slot call: per-entry setter loop in `0x1401f7560` (`0x1401f766d`),
   twice per item in each of the 7 `+0x240/+0x248` pairs (e.g.
   `0x1403941ca` + `0x14039420f`), and per query release (`+0x98` sites
   each re-init). The init stub (`0x1401895d0`) only returns the cached
   interface, so hoisting is behaviour-identical; saves IAT calls
   proportional to workshop item counts in refresh paths.
3. **Tile side-file binary read** (softens session-2 fix 3 per
   finding 7): give `0x1401f1900` a binary mode (or `"rb"` twin) and
   use it at `0x140566ded`; keep `"r"` for known-text callers. The
   token-compare at `0x140566eec` is unaffected (first-NUL scan still
   applies to the buffer), but the `fread_s` length equality at
   `0x1401f1ba0` stops depending on text-mode translation not
   occurring. Symmetrically audit writer `0x1401f1320` `"w"` (flag
   semantics now pinned, finding in Corrections).
4. **Retain mount-ring capacity on rebuild** (minor): clear
   `0x1408db930` frees the items buffer (`0x1408db98d`) and push
   regrows from 32 (`0x140182af2`/`0x1408db9e7`); every rebuild
   (`0x140600cb1`, `0x140297f47`, `0x140847202`) pays free+reallocs.
   Clearing entries+count only (keeping capacity) is safe here since
   rebuilds immediately re-push. Infrequent path — low priority.
5. Session-2 proposed fixes 2 (check fread in `0x140182d10`), 4 (tile
   loop divisor guards), 5 (save.xml.bak before overwrite — now also
   covers the version-mismatch rewrite at `0x1402781cb`), 6 (drop
   redundant copy in `0x140183bc0`/`0x1401f1650`) stand unchanged; see
   session 2 in this file.

### Exact next step for the following session
1. **UGC callback middle (optional)**: r2 script5 completed and
   corroborated findings above (`scratch/r2_pdf5_clean.txt`); the only
   unread slice is `0x1405fa8f0` middle `0x1405fab1a–0x1405facd0`
   (stride-0x70 slot field fills after the folder copy at `0x1405fab11`)
   — objdump it if the dst+0xf8 ring entry layout is ever needed.
2. **Save-read neighbours (coordinate D)**: builder `0x1402789f0`
   (defaults string at obj+0x60; TLS guard at `0x140d0305c`) and the
   0x87×0x58 singleton table compacted by defaults (singleton
   `0x14021abb0`+0x28) — identity unknown. D's `0x1402782f0` XML key
   names for tail fields +0x34/+0x38/+0x3c/+0x40/+0x48 (strings near
   `0x140b50xxx`) would name the clamp/version fields.
3. **cef64f dil sources**: trace edi at `0x14083f225`/`0x14084428d`/
   `0x14084434a`/`0x14088f9df` from their function entries (state-enter
   functions; B/C/I may already have entries) to confirm tile-editor
   gate value; then slot42-family identity (`0x1401c37b0` slots
   +0x150/+0x158/+0x160/+0x178 with constant 571490) if pursued.
4. **MP mod-file disk endpoint (coordinate A)**: A mapped envelope
   outer types 0xf/0x10 and the host applier `0x140855e20`; K needs
   only where downloaded bytes land on disk — check A's applier cases
   for the mod-file inner types against writer helpers
   (`0x1401f1320` family / `0x140182970` staging in `0x140846630`
   type 16 is the menu-side analogue).
5. **Re-verify `0x1401f43e0` arity** from its pdf (`scratch/r2_pdf_clean.txt`
   has it): single-arg base getter vs (out, rel) — affects session-1
   finding 1's prototype in SYMBOLS-K line 1.
6. **297840 object identity (coordinate A)**: cfg rings at +0xd8/+0xf0/
   +0x128 and int fields +0x120/+0x124 — check against A's
   `swa_server_config`/settings types for a +0xd8 string ring.

### Symbols/types written this session
- `symbols/SYMBOLS-K.txt`: appended correction lines for `0x140cef64f`
  (renamed `game_session_active_flag`), `0x1401f7560` (success tail),
  `0x1401f1900` and `0x1401f1320` (flag semantics); new entries for
  `0x140182970`, `0x140182b90`, `0x140600c70`, `0x140278840`,
  `0x1408fd210`, `0x14093b400`, `0x14017b5c0`, `0x1408db930`,
  `0x1408db9c0`, `0x1401f7320`, `0x1405fa8f0`, `0x1401c3730`,
  `0x140297840`, `0x1401f7780`, and RTTI TD data labels
  `0x140cd38d0`/`0x140ce42a0`/`0x140cdab30`.
- `types/TYPES-K.h`: `k_save_xml_settings_obj` (defaults/reader tail
  fields), `k_steam_ugc_query_obj` (embedded CCallResult at +0x10,
  handle +0x38, filter ring +0x48), `k_workshop_item_entry_2630`
  (published id at +0 only), note on the stride-0x70 install-folder
  ring slots at dst+0xf8, and the cef64f correction note.

## 2026-12-08 23:14 UTC — session 4 (1f43e0 arity closed, issue_id token dissected, settings/game_data keys named, cef64f dil solved, MP mod-file endpoints found)

### What I looked at this session
- Executed all six session-3 next steps. Methods: objdump slices
  (`scratch/s4_*.txt`: `0x1401f43e0`, `0x1401f4350`, `0x1405fa8f0` full,
  `0x1402782f0`, `0x140278840`, `0x1402789f0`, `0x1401c36f0–0x1401c394b`,
  `0x140297840`, `0x140927640`, `0x140846630` type-16 block,
  `0x140852b80–0x140853050`, cef64f writer windows `0x140843000–0x140844480`/
  `0x14083ef00`/`0x14088f700`, `0x14021abb0`, `0x1408fd570`, `0x14093dbd0`,
  `0x1408fd750`, `0x1401893d0`, `0x1409b652c`, `0x14021ce40`, `0x14021cf70`)
  plus python PE literal/qword reads and an E8/E9 rel32 census to the file
  writer helpers. No fresh r2 `aaa` needed (objdump sufficed). Binary sha256
  unchanged (`d854d698…c86e0`). Overlap checked: A owns `swa_server_config`
  (distinct object, finding 6), C owns `0x140846630` drain (corrected below),
  D owns `0x1402782f0` head (tail keys are new here).

### Corrections to earlier sessions
- **`0x1401f43e0` is single-argument** (session-3 next step 5 closed):
  `rcx`=out wstring only (saved to rbx at `0x1401f43ff`, returned in rax at
  `0x1401f4539`); caller `rdx` is never read — it is overwritten
  (`mov rdx,rbx` at `0x1401f441c`) before the convert call. Real semantics:
  getter `0x1401f4350` returns TLS static `k_string16` at `0x140d04ad0`
  (guard `0x140d03050`); if its len `[+8]!=0` (`0x1401f4412`) that override
  narrow string is converted to wide into out (`0x14017b5c0` at
  `0x1401f4422`); else `SHGetFolderPathW` (IAT `0x140a97860`, csidl `0x801a`
  at `0x1401f443c`) + wide `"\Stormworks\"` (`0x140b93040`, len 0xc) appended
  via `0x14093b5e0` at `0x1401f44e4`; failure → empty wstring (`0x1401f450c`).
  Session-1 finding 1's "+ caller's relative path" and prototype
  `(out, rel)` are wrong; callers concatenate rel themselves (as already
  proven for `0x1401f1900` flag==0). Who writes the override string at
  `0x140d04ad0` is still unknown.
- **Worker C's "push `0x140182970` twice in `0x140846630`" is wrong**
  (re-confirmed): the exhaustive E8 census again finds exactly 4 sites
  (`0x140297f74`, `0x140600d98`, `0x140600f3c`, `0x140846cb1`); in the
  type-16 block there is one push at `0x140846cb1`, preceded only by string
  builds. C's "looks up mod.xml via `0x1401f1320`" also inverted: that call
  at `0x140846aa6` is the file **write**, and `mod.xml` is then searched in
  the written path string via `0x14099f958` at `0x140846ac1`.
- **cef64f tile-editor source is 1, not "likely 0"** (session-3 TYPES note):
  `mov edi,1` at `0x14088f959`, then `dil` stored to singleton bytes
  (`0x14088f9c0/c9/d2/db`) and to `0x140cef64f` at `0x14088f9df`, paired with
  `0x140cef64e`=0 imm. The other dil sites store 0: `xor edi,edi` at
  `0x14083f1c7` (→ `0x14083f225`) and `xor edi,edi` at `0x14084370c` (→
  `0x14084428d`/`0x14084434a`, with no edi write in between — the register is
  used as the function's zero constant across calls, callee-saved rdi).

### Concrete findings
1. **UGC callback middle completed — stride-0x70 slot layout**
   (`0x1405fa8f0`, full read this session). Per installed entry the slot in
   ring `dst+0xf8` is zero-initialised (`0x1405faad2–0x1405fab29`) then
   filled: `+0x00` wide wstring = install folder (narrow→wide convert
   `0x14017b5c0` at `0x1405fac79`, 0x20-byte movups move into slot at
   `0x1405fac8e`); `+0x20` qword = timestamp out-param from the `+0x248`
   call (`[rsp+0x34]`, stored `0x1405facb9`); `+0x28` uint16 = `0x100`
   (`0x1405facbd`); `+0x30` k_string16 copied from entry `+0x18`
   (`0x14017b4a0` temp at `0x1405fab38`, append+len at `0x1405fab69/72`);
   `+0x40` dword = same timestamp (`0x1405fac66`); `+0x48` qword =
   published id `[r14]` (`0x1405fac6c`); `+0x50` k_string16 from entry
   `+0x99` (`0x1405faba4`); `+0x60` k_string16 from entry `+0x1ffb`
   (`0x1405fac07`). Each entry string is temp-copied then appended into the
   slot then freed — same double-copy pattern as findings in session 2.
2. **Builder `0x1402789f0` is a random-token generator, and settings field
   +0x60 is `issue_id`.** Static alphabet string at `0x140d067f0` (TLS guard
   `0x140d0305c`, initialised once: literal at `0x140b515c8` =
   `"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789"`, 62
   chars). Output: 63 chars of `alphabet[((seed>>16)&0x7fff) % 62]` with
   MSVC LCG `seed = seed*0x343fd + 0x269ec3` (`0x140278adf`), plus a final
   check char `alphabet[32 - (sum & 0x1f)]` (`0x140278b49`) = 64 chars.
   Seed source 1: SteamUser context `0x140cc56c8` (initializer `0x1401893d0`,
   version string `"SteamUser023"` at `0x140b851b8`) vtable `+0x10` call at
   `0x140278ac7`, low dword taken (`mov r14d,[rax]`). At iteration 32 the
   seed is replaced by a seconds-since-epoch time value from `0x1409b652c`
   (FILETIME→epoch conversion, const `0xfe624e212ac18000` add at
   `0x1409b6555`). Generation sites: defaults `0x140278840` unconditionally
   (`0x14027898e`, copied into obj+0x60 at `0x14027899e`) and loader
   `0x1402782f0` when issue_id len `[obj+0x68]==0` (`0x1402787ca`→
   `0x1402787d4`). So on a normal load with a saved issue_id the defaults
   token (SteamUser call + time call + 63 iterations) is generated and then
   discarded; on a fresh/corrupt profile it is generated twice (defaults,
   then loader) and the second token is the one written back.
3. **Settings `save_data` tail fields named** (loader `0x1402782f0` keys,
   python-read literals; D mapped the audio head): +0x00 `flags` (int,
   loader default 0), +0x2c `mouse_sensitivity` (float, loader default 0.0f
   vs defaults-init 0.1f at `0x140278867` — same missing-key pattern D
   flagged for volumes), +0x30 `mouse_aspect` (1.0f), +0x48 `data_version`
   (loader default 0; defaults =5), +0x50 `resume_save_name`, +0x60
   `issue_id`, +0x34 `fov_first_person`, +0x38 `fov_first_person_vehicle`,
   +0x3c `fov_third_person` (all loader default 70 = `0x46`, matching the
   reader's [60,110] clamp), +0x28 `mouse_smoothing` (bool, 1), +0x40
   `physics_timestep` (float, loader default 0.0f; reader zeroes unless
   exactly 60/120/180), +0x44 `wildlife` (bool, 1), +0x154
   `editor_autosave_slot_vehicle`, +0x158
   `editor_autosave_slot_microprocessor`, +0x160 `language_file_name`,
   +0x170 `language_file_store` (via `0x1408f3920`, default 1), +0x06
   `hud_pinned_clock`, +0x07 `hud_pinned_player_names`, +0x0d
   `hud_pinned_hide_chat`, +0x0c `hud_pinned_keybind_hints`, +0x08
   `hud_pinned_data_labels` (int, 1), +0x0f `tutorial_completed`, +0x0e
   `video_tutorials`, +0x10 `autosave_disabled`. Exotic tails: +0x70 passed
   to `0x1408fd3c0` (`editor_preferences` sub-object, unchanged), +0xd0 int
   via `0x14093dbd0` under hardcoded key `third_person_camera_mode`
   (`0x140b51370`, found-or-create + atoi/itoa shape), +0xd4 via
   `0x1408fd750` under key `default_appearance` (`0x140b51330`).
4. **Singleton `0x14021abb0` is the keybindings table.** TLS static at
   `0x140d07a80` (guard `0x140d1a8ac`), init call `0x140213e30` (worker's C
   key-table init), 0x87 entries stride 0x58 at +0x28. Defaults loop
   (`0x140278960`) copies per-entry default→current field pairs
   (+4→+0, +c→+8, +14→+10, +24→+20, +1c→+18, byte +29→+28) for all 135
   entries — a reset-to-defaults pass on every settings load. Loader calls
   `0x1408fd570` (doc, parent node, stack=singleton) which finds/creates
   child node `keybindings` (`0x140b51208` at `0x1408fd58f`) and applies
   entries via `0x1408f7850` (`0x1408fd61e`).
5. **MP mod-file disk endpoints found (both sides).**
   - Sender (client, loop in the function containing `0x140852c10`):
     per entry (stride 0x30 ring at `[rbp+8]`), basename via `0x14017bc40`
     (`0x140852c5f`), extension gate `0x140212050` (`0x140852ca1`), then
     `read_user` `0x1401f1900` with **flag=1 (full path), text mode "r"**
     at `0x140852cc3`; on success compresses via `0x14021ce40`
     (`0x140852ce4`: bound-sized alloc, core `0x14017d880`, output
     `[u32 orig_len][payload]`) and enqueues via `0x14023de40` at
     `[r15+0xf0]` with (index formatted `"%u"` `0x140b915f8`, filename,
     compressed data) at `0x140852d0f`. Read failure or empty file →
     silently skipped (`je 0x140852d46`), no retry/log in the slice.
   - Receiver (menu queue drain `0x140846630` type 16): decompresses entry
     bytes via `0x14021cf70` (reads u32 orig len at `0x14021cfc9`+a3,
     core `0x14017dd50`) at `0x140846a78`, adds size to KB counter
     `[ctx+0x694]`, **writes via `0x1401f1320` text mode "w", flag=0** at
     `0x140846aa6` to relative path built at `0x1408469d1` =
     `"working"` + `"/mods_temp/"` (`0x140b85db8`/`0x140b157b8`) + entry
     path (entry string at `+0x10`/`+0x20` len `+0x18`/`+0x28` in the two
     build copies). Only if the written path contains `"mod.xml"`
     (`0x140b15890`, strstr at `0x140846ac1`) is the staging folder
     (user-folder + `"working/mods_temp/"` + entry prefix) pushed as a
     mount (`0x140846cb1`, single site). Extensions admitted by the type-16
     gate include binary types (.mesh/.bin/.png/.ogg per `0x140212050`
     list from session 1), so both endpoints mishandle binary files:
     sender read fails the `fread_s` exact-length check on CRLF content,
     receiver write translates `\n`→CRLF. See proposed fix 1.
6. **`0x140297840` object identified: the `game_data` save section.**
   Wrapper `0x140927640` finds/creates child node `game_data`
   (`0x140ba4b60`) under the parent and tail-calls `0x140297840`
   (read path `0x1409276f1`, write path `0x1409277bd`, binary-mode path
   `0x14092785c` when ctx mode dword `[ctx+0x20]==1`). This is NOT worker
   A's `swa_server_config` (extent exactly 0x128, steam-id queues): this
   object's rings at +0xc0/+0xd8/+0xf0/+0x128 are k_string16 rings cleared
   by `0x1408db930`, extent ≥0x150. Fields (key literals): +0x88 vec3
   `player_pos` (24-byte copy `0x140297929`), +0xa4 `day_tick`, +0xa8
   `day`, +0xac `month`, +0xb0 `year`, +0xb4 `weather`, +0xb8
   `total_playtime`, +0x140 string `rogue_mode_save`, +0xc0 ring
   `active_playlists`/`playlist_name`, +0xf0 ring
   `unlocked_components`/`component_name`, +0x108 ring via `0x1408fe900`
   `unlocked_research` (element-name stack literal is the single char
   `'r'` at `0x140ae2194`), +0x120 `currency`, +0x124 `research_points`
   (default 5), +0x128 ring `missions`/`mission`, +0x04 bool
   `is_create_character`, +0x08 sub-object `character_visual_data` (via
   `0x1408feff0`); entry registers `difficulty_settings` /
   `game_mode_settings` descriptors into singleton `0x140296940()+0x48`
   (`0x140297882`/`0x14029789e`). The +0x50/+0x68 int range-zeroing
   (`0x140297ece–0x140297f0c`) is gated by bits 0/1 of byte
   `[singleton+0x104]`. Mount rebuild remains read-only:
   `[ctx+0x24]==0` at `0x140297f39` after `active_mods` load.
7. **SteamUser context pinned: global `0x140cc56c8`** (initializer
   `0x1401893d0` = GetHSteamUser + FindOrCreateUserInterface with
   `"SteamUser023"`; simple accessor stub at `0x140189400`). Slot `+0x10`
   shape at 3 sites: called with a stack out-ptr, returns ptr in rax,
   caller dereferences qword/dword (token seed `0x140278ac7`; ctx+0x3e8
   stores at `0x140844340` and `0x140844379`). Method name not claimed.
   Slot-family refinement (`0x1401c3730`/`0x1401c37b0`): the constant
   `571490` (`0x8bea2`) passed as edx is the app id value; slots are
   +0x148 `(appid, 0)`→handle, +0x150 `(appid, ptr)`→handle, +0x158
   `(handle, ptr)` via indirect vtable load, +0x160 `(handle, bufptr)`
   gated on an empty-string compare, +0x178 `(handle, ((byte^1)<<1))`.
   Identities still unproven — shapes only.

### Proposed fixes (write-ups only — nothing applied, per GOAL.md)
1. **Binary mode for the MP mod-file pipeline (extends session-3 fix 3).**
   Sender reads at `0x140852cc3` (text `"r"`) and receiver writes at
   `0x140846aa6` (text `"w"`), both through the `0x1401f1900`/`0x1401f1320`
   family, for files whose admitted extensions include binary types.
   Symptoms: sender silently drops any file containing a CRLF pair (fread_s
   length mismatch) and truncates at 0x1A semantics; receiver corrupts
   `\n` bytes to CRLF on disk. Proposed: binary variants (`"rb"`/`"wb"`)
   used at these two sites and at the tile side-file (`0x140566ded`);
   keep text mode for XML/script callers. Risk: low; paths are file-isolated.
2. **Generate `issue_id` only when needed.** Remove the unconditional
   generation in defaults (`0x14027898e`); the loader already regenerates
   when the loaded value is empty (`0x1402787ca`). Saves a SteamUser call +
   time call + allocs per startup load, and avoids generating a token that
   is then overwritten. Caveat: the parse-fail rewrite path writes defaults
   directly — written issue_id would be empty until next successful load,
   which then generates one via the loader path. Behaviour-visible only to
   whatever consumes issue_id uniqueness timing.
3. Session-3 fixes 1 (mount probe reverse+break), 2 (hoist ContextInit),
   4 (mount-ring capacity retention) and session-2 fixes 2/5/6 stand.
   Session-3 fix 3 is superseded by fix 1 above (same change, wider scope).

### Exact next step for the following session
1. **Sender function identity:** walk back from loop head `0x140852a70` to
   the entry of the function containing the `0x140852c10` loop (slice
   `0x140852000–0x140852b80`) to name the client mod-send routine and its
   callers; check whether read failure there logs anywhere upstream.
2. **Override string writers:** find stores to `0x140d04ad0` (narrow string
   behind `0x1401f4350`) — python RIP-relative census; determines when the
   user-folder override branch in `0x1401f43e0` is ever taken (command
   line? profile switch?).
3. **Receiver entry fields:** confirm type-16 entry layout at `0x140846630`
   (path string base `+0x10` vs `+0x20` in the two build copies at
   `0x1408469c8`/`0x140846859`) against C's queue-entry map; coordinate, do
   not duplicate C's drain analysis.
4. **`+0x70 editor_preferences` and `+0xd4 default_appearance` sub-loaders**
   (`0x1408fd3c0`, `0x1408fd750`): only if a K-relevant file path hides in
   them (slave to step 2's census results if time remains).
5. **Slot42 family** (`0x1401c37b0` slots +0x150/+0x158/+0x160/+0x178):
   identify via the +0x158 indirect-call return use and the
   `0x1401c394b` tail (arg at `[rsp+a8]` ring walk); otherwise leave
   shapes-only. Low priority for K.

### Symbols/types written this session
- `symbols/SYMBOLS-K.txt`: correction lines for `0x1401f43e0` (single-arg
  out-only), `0x140cef64f` (tile-editor dil=1), `0x1401c3730` (appid
  constant 571490), `0x140297840` (game_data identity); new entries for
  `0x1401f4350`, `0x1402789f0`, `0x14021abb0`, `0x1408fd570`, `0x14021ce40`,
  `0x14021cf70`, `0x140927640`, `0x1401893d0`, and data labels
  `0x140cc56c8`, `0x140d04ad0`, `0x140d07a80`, `0x140d067f0`.
- `types/TYPES-K.h`: appended session-4 block — named `save_data` fields
  for `k_save_xml_settings_obj` (fov/mouse/issue_id/etc. offsets),
  `k_ugc_install_slot_70` layout, `k_game_data_obj` partial layout, keybind
  entry note, SteamUser context note, and the cef64f tile-editor=1
  correction.

## 2026-12-08 23:17 UTC — session 5 (sender function identified, override string proven dead, receiver fields confirmed vs C, sub-loader negative result)

### What I looked at this session
- Executed session-4 next steps 1–4 (step 5 slot42 left low-priority).
  Methods: python PE scans (`scratch/s5_scan.py` → `s5_scan_out.txt`:
  int3/prologue census, jump-table read, exhaustive E8/E9 rel32 census,
  RIP-relative scan, literal scan; `scratch/s5_scan2.py` →
  `s5_scan2_out.txt`: caller-entry pad search + expanded brute-force
  RIP scan + raw-qword VA search) and objdump slices (`s5_sender_head.txt`
  `s5_sender_up.txt` `s5_case15.txt` `s5_term.txt` `s5_caller.txt`
  `s5_1f04a0.txt` + r2 pdf3 window for `0x1401f04a0`, `s5_recv16.txt`,
  `s5_8fd3c0.txt`/`s5_8fd750.txt`, `0x140277b50` head, `0x1402c2260`
  false-positive check). No fresh r2 `aaa` needed. Binary sha256
  unchanged (`d854d698…c86e0`). Overlap: C's queue-entry map for
  `0x140846630` confirmed from the K side only (finding 6); A/F own the
  `0x14086a4c0` tick function and `0x140855e20` applier — endpoint only.

### Corrections to earlier sessions
- **Session-4 finding 5 direction was wrong: the mod-file sender is
  HOST-side, not client.** The sender enqueues a terminator object with
  vptr `0x140b0d100` whose RTTI TD (`0x140cca250`, COL `0x140bf3a38`,
  python-read name) is
  `c_network_message_server_to_client_downloads_complete` — server→client
  by class name (finding 2). Session 4's endpoint addresses are
  unaffected; only the "Sender (client…)" label is superseded.
- **User-folder override string is dead in the shipped binary**
  (session-4 "writers not yet found" closed negatively; finding 5).

### Concrete findings
1. **Sender function identified: `0x140851de0`** (4241 B). Single
   function: prologue `0x140851de0` (rcx→rbx, rdx→rdi, r8→r14,
   sub rsp 0x1c8), `ret` at `0x140852e70`, jump table at `0x140852e74`,
   no int3 pad inside (python census). Exhaustive E8 census: exactly
   **one call site**, `0x14086ab2b`, inside `0x14086a4c0` (entry
   verified: int3 pad at `0x14086a4b3` + prologue; r2's 10970 B
   `fcn.14086a4c0` may still merge neighbours — network-lane function,
   K records endpoint only). At the call site the same args
   (rcx=net_obj rbx, rdx=rsi, r8=rdi) are passed immediately after an
   identical-args call to `0x14085e920` (`0x14086ab1d`) and before a
   per-element applier loop over the pointer ring at
   `[net_obj+0xce308]` calling `0x140855e20` (A's host applier) at
   `0x14086ab6a`. Structure: outer loop over pointer ring at
   `[arg3+0x190]` (cap +0x198, head +0x19c, count +0x1a0); per queue
   object, entry ring at `+0xc0` (count `+0xd0`) dispatched on
   `[entry+8]` via table at `0x140852e74` (base `0x140000000`):
   type 1→`0x140851f16`, 2→`0x1408528fa`, 3→`0x1408529c2`,
   5→`0x140851ec5`, 14→`0x140852a1f`, 15→`0x140852a58`; types 4 and
   6–13 (`cmp $0xe,%eax; ja`) fall to the shared advance at
   `0x1408528b3` (inc index, next entry or clear queue ring via
   `0x1408d3f20` at `0x1408528e0` — dropped silently). Type 14
   (57 B): fetches entry via `0x1408bb260` and pushes it into the
   net-object ring at `+0xce338` (the ring the caller then drains at
   `0x14086ab9f` for type-14 entries) — metadata only.
2. **Case 15 = send every mount to this client, then terminator.**
   Iterates the global mount ring **inlined** (items `0x140cfed30`,
   cap `+0x38`, head `+0x3c`, count `+0x40`; singleton-init blocks at
   `0x140852a70`/`0x140852ad6` are the inlined `0x140182900`).
   Per mount: copy mount string, narrow→wide (`0x14017b5c0` at
   `0x140852bca`), recursive-collect into a local ring via
   `0x1401f04a0` (`0x140852be6`, mgr = `[arg2+8]` at `0x140852bd0`,
   stack flag byte = bl = 0 from `xor ebx,ebx` at `0x140852b74`).
   Per file (stride-0x30 collected entries): narrow-convert
   (`0x1408dcc90`), strip mount prefix (`0x14017bc40` at `0x140852c5f`
   with r8d = mount len `[rsp+0x78]`, r9d = −1 → mount-relative path
   at `[rbp+0x20]`), extension-gate a copy (`0x140212050` at
   `0x140852ca1`), read flag=1 text-mode (`0x1401f1900` at
   `0x140852cc3`), compress (`0x14021ce40` at `0x140852ce4`), enqueue
   (`0x14023de40` at `0x140852d0f` into `[queue+0xf0]` with mount
   counter esi formatted `"%u"` (`0x140b915f8`) at `0x140852cf6` —
   esi increments per **mount** at `0x140852dc4`, so the index string
   is the 0-based mount index, rebuilt per file). After the last
   mount (`esi >= count`, `0x140852ad0`): alloc 0x10
   (`0x140852dd7`), `[obj+8]=0x11` (`0x140852de6`),
   `[obj]=0x140b0d100` (`0x140852df4` = downloads-complete vtable,
   slot0 `0x14008fce0`), pushed raw into the same `[queue+0xf0]` ring
   (inline grow via `0x1408e2260` at `0x140852e1c`, store at
   `0x140852e3c`), then jumps to the queue-advance tail `0x14085289a`.
3. **Read failures upstream of the receiver: none — silently dropped.**
   Case 15 has no logging call on any failure path: extension-gate
   fail → `je 0x140852d65` (next file), read fail or empty file →
   `je 0x140852d46` (free buffer, next file), loop tail only frees
   temps and `inc edi` (`0x140852d91`). The only literal referenced in
   the whole case is `"%u"`. Consequence: a file that fails (e.g.
   binary content tripping the text-mode `fread_s` check, session-4
   finding 5) is simply absent from the stream; the receiver still
   gets the type-0x11 terminator and clears its busy byte, so the
   client proceeds with a silently incomplete mod set.
4. **Whole case 15 runs synchronously on the tick caller's thread.**
   The sole call site (`0x14086ab2b`) sits inline in the network
   queue-processing function with no budget/yield around it: all
   mounts × recursive directory collects × synchronous text-mode
   reads × compressions complete before the `0x140855e20` applier
   loop that follows. The recursive collect is also re-run from
   scratch for every type-15 entry (no caching of listings).
5. **Recursive collect helper dissected: `0x1401f04a0`** (callers
   exactly 3 by E8 census: self `0x1401f058b`, menu virtual_176
   startup `0x14084537f`, sender case 15 `0x140852be6`).
   `collect(mgr, wide_dir, out_ring, ctx_r9, stack_flag)`: converts
   dir wide→narrow (`0x1408dcc90` at `0x1401f04fe`), calls listing
   `0x1401f0680` at `0x1401f0525` with
   stack bytes (arg5 = caller's 5th byte, read via
   `movzbl 0x100(%rsp)` at `0x1401f0509` → `[rsp+0x20]`; arg6 =
   imm 1 at `[rsp+0x28]`). Entries stride 0x30 (wstring +0, qword
   +0x20, bytes +0x28/+0x29); byte `+0x29 != 0` = directory →
   recurse on the converted subpath (`0x1401f058b`, flag preserved);
   else copy the entry (wstring + qword + both bytes) into the
   output ring via inline slot push (grow `max(32,2·cap)` via
   `0x1408e5280` at `0x1401f05ba`; slot assembly at
   `0x1401f05e2–0x1401f0629`). Local listing freed at `0x1401f0646`.
6. **Receiver type-16 entry fields confirmed (vs C's map).** In the
   path build (`0x140846860–0x1408469e1`): string at entry `+0x10`
   (len `+0x18`) is appended at `0x1408469c8` and string at `+0x20`
   at `0x1408469e1` (append helper `0x14017b9a0`). Roles match the
   sender exactly: `+0x10` = mount-index digit string (sender
   `"%u"` mount counter; C validates digits + len 1..4), `+0x20` =
   mount-relative path (must start `/`/`\`, no `..`, contains `.`),
   `+0x30` = compressed-data k_string16 for `0x14021cf70`. Session-4
   ambiguity ("+0x10 vs +0x20 in the two build copies") is resolved:
   both copies append str1 then str2; there is one layout. C owns
   the validation/drain analysis; K adds the sender-side provenance.
7. **Override string proven dead (see Corrections).** Evidence:
   (a) E8 census to getter `0x1401f4350` = exactly 2 sites, both
   inside `0x1401f43e0` (`0x1401f440d` len test, `0x1401f4417` use);
   (b) RIP-relative refs to `0x140d04ad0` only inside the getter
   (zero-store `0x1401f4389`, len zero `0x1401f4390`, lea
   `0x1401f4397`, lea-return `0x1401f43c8`) plus the atexit dtor at
   `0x140a95c10` (loads buf `0x140a95c14`, zeroes len `+8` at
   `0x140a95c27`); (c) expanded brute-force RIP scan (any opcode,
   modrm-preserved disp32, instr len 6–15) finds only the adjacent
   global `0x140d04ae0` beyond those — ruled out as a false positive:
   it is a TLS-init guard dword for a static at `0x140d06938`
   (cmp/lea at `0x1402c2280`/`0x1402c2288`, movups init at
   `0x1402c22a4`); (d) raw qword search for the string's VA in the
   whole image: none. Caveat recorded honestly: a writer using a
   pointer computed from some other base is not excluded by RIP
   scans, but no code outside `0x1401f43e0` ever obtains the pointer
   (getter has no external callers), so no such writer can exist in
   the shipped binary. The `SHGetFolderPathW` branch is always taken;
   the override branch (and the second getter call at `0x1401f4417`)
   is unreachable.
8. **`editor_preferences`/`default_appearance` sub-loaders contain
   no file I/O (session-4 step 4 closed negatively).**
   `0x1408fd3c0` finds/creates node `"editor_preferences"`
   (`0x140b511b0` lea at `0x1408fd3d5`) and calls field serializer
   `0x140277b50` (XML key calls `0x140192ce0`/`0x1408f36c0`/
   `0x1408fc560` with literals at `0x140b50010`+) — in-memory only.
   `0x1408fd750` handles `"default_appearance"` (`0x140b51330` at
   `0x1408fd765`) then `"graphics_data"` (`0x140b51888` at
   `0x1408fd915`), calling `0x1408fb390` at `0x1408fd8dd`. Neither
   slice references any file helper (`0x1401f1900`/`0x1401f1320`/
   `0x140183600`/`0x1401f0680` absent from both call lists).

### Proposed fixes (write-ups only — nothing applied, per GOAL.md)
1. **Time-slice or offload host mod-send (case 15).** Evidence:
   finding 4 — every mount recursion + read + compress runs inline
   at `0x14086ab2b` in the network tick, so a client joining a host
   with many/large mods stalls the tick for the total mod bytes
   (plus a full recursive listing per mount). Proposed: process a
   bounded number of files (or one mount) per tick, keeping sender
   state (mount index esi, collected ring) in the queue object, and
   enqueue the type-0x11 terminator only after the final file — the
   receiver (`0x140846630` type 17) already tolerates arbitrary
   interleave timing since it just clears its busy byte. Alternative:
   run case 15 on a thread task like the tile loader. Risk: message
   ordering per queue must stay (files then terminator); other types
   in `0x140851de0` must not be starved — budget only type 15.
2. **Log dropped files in case 15.** Today ext-gate/read/empty
   failures skip silently (finding 3) and the client cannot tell a
   complete mod set from a truncated one. Proposed: log the
   mount-relative path + reason at each skip (`0x140852d65` /
   `0x140852d46` tails) on the host. Risk: none (log-only); pairs
   with session-4 fix 1 (binary mode) which removes the common cause.
3. **Drop the dead override branch (or single getter call) in
   `0x1401f43e0`.** Finding 7: the branch is unreachable and the
   getter is called twice on that path (`0x1401f440d`/`0x1401f4417`).
   Keeping a single call + cached pointer removes a redundant call
   on a path taken by all 48 `0x1401f43e0` call sites' resolver; or
   delete the branch entirely if the override was dev-only. Risk:
   if a future/test build writes the override, behaviour changes —
   flag as deliberate. Low priority (empty-branch cost is one call).
4. Session-4 fixes 1 (binary MP pipeline), 2 (issue_id on demand)
   and sessions 2–3 fixes stand unchanged.

### Exact next step for the following session
1. **Other sender cases' file I/O:** types 1/2/3/5 in `0x140851de0`
   (entries `0x140851f16`/`0x1408528fa`/`0x1408529c2`/`0x140851ec5`;
   type 1/2 reference `"v1.15.27"` at `0x140851fa6`/`0x140852040`) —
   check whether any reads files (coordinate A/F network lane; K
   needs only file-I/O endpoints). Type 2 already calls
   `0x140852eb0` at `0x140852903`.
2. **Enqueue helper `0x14023de40`:** confirm it allocates the
   type-16 message object (vptr/type +8) and copies index/relpath/
   data fields as mapped in TYPES-K — completes the sender→receiver
   object provenance.
3. **Texture/mesh streaming audit (untouched K territory):** locate
   the actual file read behind deferred texture creation
   (`0x14020f200`/`0x14020f2a0`, session-1 finding 7) and audit
   `0x140183bc0`'s 26 call sites for synchronous per-frame reads
   (shader/texture loaders) — the mount-probe double-open
   (session-2 fix 1) makes every type-5 read pay it.
4. **Receiver path composition:** verify the full write path build
   in `0x140846630` (user-folder base `0x1401f43e0` call at
   `0x140846af7`, prefix extraction, `"working"`+`"/mods_temp/"`+
   index+relpath) against C's drain analysis — coordinate, do not
   duplicate; K endpoint is only where bytes land on disk.
5. **Slot42 family** (`0x1401c37b0` slots +0x150/+0x158/+0x160/+0x178):
   carried over, low priority; identify via the +0x158 indirect-call
   return use and `0x1401c394b` tail, else leave shapes-only.

### Symbols/types written this session
- `symbols/SYMBOLS-K.txt`: new entries for `0x140851de0`
  (`dispatch_connection_queue_entries`), `0x140852a58` (type-15 case;
  CASE-block entry — may need reviewer tolerance, cf. `0x140297840`
  precedent), `0x1401f04a0` (`collect_directory_files_recursive_into_ring`),
  `0x14086a4c0` (`network_object_process_pending_queues`, endpoint
  only), `0x140b0d100` (downloads-complete vtable data); correction
  lines for `0x1401f4350` and `0x140d04ad0` (dead override).
- `types/TYPES-K.h`: appended session-5 block — `k_queue_entry_hdr`,
  `k_mod_file_message_16` (index/relpath/data string offsets),
  queue-owner/outbound ring offsets for `0x140851de0`.


## 2026-12-08 23:20 UTC — session 6 (sender cases 1/2/3/5 negative, enqueue helper dissected, texture .txtr read located, 183bc0 audit, receiver path verified)

### What I looked at this session
- Executed session-5 next steps 1–4 (step 5 slot42 left low-priority).
  Methods: python PE/.pdata censuses (`scratch/s6_scan.py` →
  `s6_scan_out.txt`: .pdata function map (26,482 entries) + E8/E9 census for
  `0x140183bc0`/`0x140183600`/`0x1401f1900`/`0x1401f1320`/`0x140182dd0`/
  `0x140183350`/`0x1401f1650`/`0x14023de40`/`0x1401b2530`/`0x1401ad4a0`
  with caller-function attribution; `s6_scan2.py` → `s6_scan2_out.txt`:
  census for `0x1401ad6d0`/`0x1401ad650`/`0x1401ad130`/`0x1401adc90` +
  objdump windows around all 26+12 VFS-read sites) and objdump slices
  (`s6_sender_full.txt` full `0x140851de0`, `s6_enqueue.txt`,
  `s6_deftex.txt`, `s6_texcreate.txt`, `s6_defpush.txt`, `s6_def1510.txt`,
  `s6_852eb0.txt`, `s6_fn_*.txt` for `0x1401ad350`/`0x1401935c0`/
  `0x140193960`/`0x140194070`/`0x14020c2b0`/`0x1401b96a0`/`0x1401b0740`/
  `0x14020a460`/`0x140560dc0`, `s6_recv_head.txt` receiver type-16 block,
  `0x1402c1e20` weather-texture loader). No fresh r2 `aaa` needed.
  Binary sha256 unchanged (`d854d698…c86e0`). Overlap: C owns the
  `0x140846630` drain (only the on-disk path composition verified here,
  finding 5); A/F own sender cases 1/2 and `0x140852eb0` (only the
  file-I/O endpoint audited, findings 1–2); G owns the script.lua
  `0x140183bc0` sites and E the tile-instance site (listed, not dissected).

### Corrections to earlier sessions
- **Session-1 finding 7 ("the file read itself was not yet located") is
  now located, and it is not in the deferred events.** `0x14020f200`/
  `0x14020f2a0` do no file I/O at all (finding 3a). The `.txtr` read
  happens lazily in `mm_resource_texture` vtable slot 1 (`0x1401ad350` →
  `0x1401935c0` → `0x140183600`, finding 3c).
- **Session-5/TYPES-K `k_mod_file_message_16` provenance refined:** the
  enqueue helper `0x14023de40` does copy fields 1–2 but *steals* field 3
  (buf+len swap only; cap never swapped/initialised, finding 2). The
  type-0x11 terminator does **not** use this helper (inline alloc+push in
  case 15, session 5 finding 2).

### Concrete findings
1. **Other sender cases do no file I/O.** A call census of the whole
   dispatcher `0x140851de0` (pdata `0x140851de0–0x140852eb0`, 4304 B)
   shows the only file helpers anywhere in it are case 15's
   (`0x1401f04a0`, `0x140212050`, `0x1401f1900`, `0x14021ce40`,
   `0x14023de40`). The other cases:
   - Type 5 (`0x140851ec5`): appends the uint16 at `[queue_obj+0x80]` to
     the dword ring at `[owner+0x1f8]` (grow via `0x1408e7fa0` at
     `0x140851eee`). Metadata only.
   - Type 1 (`0x140851f16`): join-compatibility check. Builds the literal
     `"v1.15.27"` (`0x140b90280`) twice (`0x140851fa6`/`0x140852040`),
     memcmp/strstr compares it against the stored string at
     `[r13+0x20]` and the single-char literal `"d"` at `0x140b92854`
     (`0x14099f958` at `0x140852067`/`0x140852080`), then enqueues status
     codes 0–8 via `0x14023d820` into `queue+0xd8` from a series of ring
     scans (div-index loops at `0x1408521a0`/`0x1408521e0`/`0x1408522b5`).
     It then allocates a **`0xf00000` (15,728,640 B) buffer** at
     `0x14085239a` with a halving retry loop (`0x1408523b6–0x1408523fc`,
     floor `0x100000`) to serialise state into singleton `0x140296940`
     fields +0x104/+0x108 (`0x1408fded0`/`0x1408fe110`/`0x1408f36c0`/
     `0x140192ce0`, `0x140852479–0x14085256b`), builds a type-7 handshake
     object (alloc 0x40, vtable `0x140b797e8` =
     `c_network_message_server_to_client_handshake` by COL `0x140bf5988`/
     TD `0x140cca9f0` python-read, type 7 at `0x1408526e6`) pushed into
     the same `queue+0xd8` ring (`0x140852769`), and stores a SteamUser
     (`0x140cc56c8`) slot+0x10 result into `[queue+0x140]` (`0x140852810`).
     No file reads/writes.
   - Type 2 (`0x1408528fa`): calls `0x140852eb0` (pdata 12,131 B; sole
     E8 caller is this site, `0x140852903`), then loops the pointer ring
     at `[net_obj+0x12248]` calling `0x1405bb3f0` per element
     (`0x1408529ae`, args elem+0x18, `[queue+0x140]`, a temp copy of the
     string at queue+0x88/+0x90, word `[queue+0x80]`, bytes +0xa2/+0xa3).
     `0x140852eb0` itself contains **none** of the file helpers
     (`0x140183bc0`/`0x140183600`/`0x1401f1900`/`0x1401f1320`/
     `0x140182dd0`/`0x140183350`/`0x1401f1650`/`0x1401f0220`/`0x140212050`
     absent from all 231 calls in its slice; only x6 `0x1401f6ed0` in the
     0x1401fxxxx range). Identity is A/F-lane; K endpoint: no disk I/O.
   - Type 3 (`0x1408529c2`): fetches the entry via `0x1408bb260` and
     pushes its pointer into ring `net_obj+0xce308` (`0x1408529f4` grow,
     store `0x140852a14`) — the ring the tick caller then drains through
     the applier (session 5 finding 1). Metadata only.
   - Types 14 (`0x140852a1f`, same fetch+push into `+0xce338` ring) and
     15 were covered in session 5.
2. **Enqueue helper `0x14023de40` dissected** (pdata 336 B; **exactly one
   E8 site binary-wide**, `0x140852d0f` in case 15).
   `(ring /*rcx→rbx = queue+0xf0*/, idx_str /*rdx→r14*/,
   relpath_str /*r8→rdi*/, data_str /*r9→r12*/)`. Alloc 0x40 via
   `0x14095ca68` (`0x14023de6d`); `[obj+8]=0x10` (`0x14023de7a`);
   `[obj]=0x140b72ee8` (`0x14023de81`) = vtable of
   `c_network_message_server_to_client_mod_file_download` (COL
   `0x140bedaa8`, slot0 `0x14023cc40`; python-read — this closes
   session 3's "no vtable" note for the s2c message: the COL scan then
   looked for the TD qword, this vtable is the COL−8 qword). Strings 1
   and 2 are copied: init `0x14017b550`, capacity from source `[src+0xc]`
   via `0x14017ca10`, memcpy len+1 incl. NUL via `0x1409a1120`, len store
   (`0x14023deba–0x14023df0f`). String 3 (compressed
   data) is **stolen, not copied**: buf and len are swapped between the
   message (+0x30/+0x38) and the caller's temp (`0x14023df12–0x14023df2d`)
   — but the capacity fields (message +0x3c, temp +0xc) are **neither
   swapped nor initialised** (the alloc's fields +0x10…+0x38 are zeroed
   explicitly, +0x3c is never written in the function). Ring push is
   inline (`0x1408e2260` grow at `0x14023df4f`, slot `(head+count)%cap`
   div at `0x14023df69`). Latent nit: message+0x3c capacity is garbage;
   harmless today because the receiver (session 4 finding 5) reads only
   buf/len before freeing, but any future append-to-data use would trust
   a bogus capacity.
3. **Texture streaming path fully located.**
   a. **Deferred executes do no I/O.** `0x14020f200` (152 B): copies the
      event's path string (buf `[ev+0x10]`, len `[ev+0x18]`) and ints
      (+0x20/+0x24/+0x28) into temps and calls the push with **type 5**
      (`mov $5,%edx` at `0x14020f270`), storing the returned node into
      the holder (`[[ev+8]+8]`, `0x14020f281`). `0x14020f2a0` (182 B):
      pushes **type 3** with an empty string (`0x140ae18ee` at
      `0x14020f2e8`), then calls `0x1401ad4a0` with the node holder,
      edx=`[ev+0x28]`, r8w=`[ev+0x10]`, r9w=`[ev+0x12]`, stack qword =
      data pointer `[ev+0x18]` (`0x14020f33e`).
      Push → `0x1401b1510` (423 B) is a **get-or-create dedup**:
      it walks both lists at mgr+0x00 and mgr+0x18 (node link +0x18)
      matching type (+0x38), path len/bytes (+0x48/+0x40 via
      `0x1409a1850` at `0x1401b1558`), and ints +0x50/+0x54/+0x58; a hit
      just increments `[node+8]` (`0x1401b16af`). A miss allocs 0x68,
      sets vptr `0x140b5b2c8` (`mm_resource`) then overwrites with
      `0x140baddb8` (`mm_resource_texture`) (`0x1401b1619`/`0x1401b1620`),
      flags +0x60/+0x64=1, refcount inc, inserts via `0x1401ad130`
      (`0x1401b1693`). Repeat creates with the same path/type therefore
      return the same node — caching lives here, not in the loader.
   b. **`0x1401ad4a0` (431 B) is an in-memory descriptor builder, no
      file/GL calls.** Alloc 0x28 desc; fields: +0x00 format (edx),
      +0x06 uint16 = r8 arg, +0x08 uint16 = r9 arg, string ring at
      +0x10. It replaces `[obj+0x30]`, freeing the old desc's string buf
      and the desc itself (sized free 0x28 at `0x1401ad53f`). Format→
      bytes-per-pixel: 1→1, 2→4, 5→16 (`0x1401ad55c–0x1401ad572`), any
      other value skips the data copy entirely (exit at `0x1401ad632`).
      Bytes = w·h·bpp (`imul` at `0x1401ad583`/`0x1401ad587`), aligned
      alloc 0x10 (`0x1409b6adc` at `0x1401ad5cd`), memcpy from the stack
      data pointer (`0x1401ad5e6`), wrapper pushed into desc ring
      (grow `0x1408e2260` at `0x1401ad60d`).
   c. **The `.txtr` file read is in the texture object's slot-1
      virtual.** `mm_resource_texture` vtable `0x140baddb8` (python-read
      slots): {0:`0x1401add20`, 1:`0x1401ad350`, 2:`0x1401ad650`,
      3:`0x14008fce0`}. `0x1401ad350` (335 B; **zero direct E8 callers** —
      virtual dispatch only): if path len `[obj+0x48]!=0` (path string
      at +0x40), temp-copies the path and calls
      `load_txtr 0x1401935c0(out, mgr=rsi, type=[obj+0x38], &path)` at
      `0x1401ad3df`; on al=0 stores the decoded words to obj+0x60/+0x64
      and GL-uploads via `0x1401ad6d0` (`0x1401ad3fd`). Else if an
      in-memory desc exists (`[obj+0x30]!=0`) it uploads that instead
      (`0x1401ad43d`) and then frees the desc and its string
      (`0x1401ad467`–`0x1401ad481`). The path branch does **not** clear
      `[obj+0x48]` (only the temp copy is freed, `0x1401ad403–0x1401ad42f`
      then jmp epilogue) — a repeated slot-1 call re-reads the file
      unless an external guard prevents it.
      `0x1401935c0` (557 B; 5 E8 sites): copies the path to a temp
      (because `0x140183600` destroys its input), reads via
      `0x140183600(mgr, dl=byte of type arg, &temp, &buf)` at
      `0x140193644`; builds a stream view and reads the header via
      `0x1401937f0`; requires magic dword **`0x52545854` ("TXTR")**
      (`cmpl` at `0x1401936ac`) and following dword ==3
      (`0x1401936b5`), else fail. Decodes via `0x140193490`
      (`0x1401936d9`), then validates: format `[out]∈1..5`
      (`0x140193712`/`0x140193719`), both dims power-of-two
      ((w−1)&w==0 at `0x140193726`, same for h at `0x140193732`),
      **w==h** (`cmp %dx,%cx` at `0x140193736`), nonzero, and
      `[out+0x20]!=0` (`0x140193745`); any failure returns al=1. The
      path is copied three times total in this function
      (`0x140193618`/`0x140193688`/`0x1401936f2`), each an alloc+memcpy.
      `0x1401ad6d0` (1457 B GL upload; only callers are the two in
      `0x1401ad350`) contains no file-helper calls (IAT GL/ceb7a0 calls
      only in its slice). Slot 2 `0x1401ad650` (65 B, 0 E8 callers) is
      likewise GL-only (`*0x140a976a0` + `0x1401ad020`).
   d. **Other `.txtr` loaders and the font path.** `0x1401935c0`'s other
      E8 sites: `0x1402c1e20` ×2 loads `"graphics/noise/weather_1.txtr"`
      (`0x140b60130`) and `"…/weather_2.txtr"` (`0x140b60188`) with type
      5 (`0x1402c1e81`/`0x1402c1ed5`); `0x140560dc0` ×2 (second path
      `"graphics/noise/fractal_noise_0.txtr"` at `0x140b92730`,
      `0x140560f88`) followed by aligned allocs at
      `0x140560eb7`/`0x140560fd1`. The font atlas is separate:
      `0x1401b96a0` (2169 B; sole caller `0x14027b9d7` in `0x14027b920`)
      reads `"graphics/fonts/noto.ttf"` (`0x140b885f8`) and
      `"graphics/fonts/noto_cjk.otf"` (`0x140b88688`) via
      `0x140183600` dl=5 (`0x1401b97b1`/`0x1401b9808` — mount probe per
      font), rasterises, pushes deferred **type 1** (`0x1401b9e0a`), then
      `0x1401ad4a0` format 2 (`0x1401b9e36`). One-time font init, not
      per-frame.
4. **`0x140183bc0` 26-site audit** (pdata caller map in
   `s6_scan_out.txt`; window classification in `s6_scan2_out.txt`):
   - dl=5 (mount-probe type) immediate: `0x14020a460`@`0x14020a7c6`
     (builds `"data/definitions/def_"+name+".xml"` — literals
     `def_`@`0x140b0ef94`, `_name`@`0x140b0ef7c`,
     `data/definitions/`@`0x140b0f0b0`, `.xml`@`0x140b0f11c`; sole
     caller `0x14046ea00`), `0x140304ee0`@`0x140305000`
     (`"graphics/particles/"` prefix), `0x14031e0e0`, tile loaders
     `0x140564fa0`/`0x140566ac0` (E/K known), `0x140575c50`,
     `0x14084b0d0` (`"data/game_constants.xml"`@`0x140b16858`,
     `0x14084b543`).
   - dl=3: `0x1401f5340`@`0x1401f552e`, `0x1402086e0`@`0x140208a6e`.
     dl=1: `0x140566fd0`@`0x140567075`.
   - dl from an object/source-type field: shader loader `0x1401b0740`
     ×2 (dl=`movzbl [obj+0x28]` at `0x1401b093c`/`0x1401b0e25`; the
     function scans for `"#include"` (`0x140b87d58`) and writes a
     14-byte constant prefix (bytes from `0x140b87c20`+) before each
     included file's content, `0x1401b098e–0x1401b09bb`; callers
     `0x1401b0250` ×3); dual-path XML loader `0x14020c2b0` (type arg
     ==4 → `0x1401f1900` flag=0 at `0x14020c30e`, else `0x140183bc0`
     dl=arg at `0x14020c3a4`, then rapidxml parse
     `0x140190570`/`0x140190790`; callers `0x1406fa300`, `0x1406fb620`,
     `0x14083fa00`, `0x140840b50`); addon script paths (G lane,
     `0x1405d3300`/`0x1405d6310`/`0x1405fcb80`); menu-state loaders
     `0x14082b630`/`0x14082d910`/`0x14082e5b0` (each also calls
     `0x1401f1900` and `0x1401f1320` nearby — dual read/write, dl source
     not traced); `0x140190860` (doc-helper cluster, dl from field).
   - Direct `0x140183600` sites (13) not via the copy-out wrapper:
     fonts (finding 3d), `"steam_api.dll"`/`"steam_api64.dll"` dl=3 in
     menu init `0x14083a7b0` (`0x14083be5e`/`0x14083c061`) — the game
     reads its own Steam DLLs through the VFS verbatim path (what it does
     with the bytes after was not opened); tile helper `0x140194070`
     dl=5; the two header decoders `0x1401935c0`/`0x140193960` (the
     latter calls `0x140193d50`/`0x140193f20` after its read — second
     format, not opened); `0x1401a9550`, `0x1402106f0`, `0x140298a70`
     (→`0x140298b50`), `0x1402cdd40` (→`0x1402cd680`), `0x140564a10`.
   - **No per-frame evidence:** every classified context is a one-shot
     loader (definitions, particles, game constants, shaders at program
     creation, fonts, tiles on the tile thread). The residual hot-path
     risk is indirect: every dl=5 site pays the mount-probe double-open
     (session-2 fix 1 as amended in session 3), and texture slot-1
     (`0x1401ad350`) re-reads per call unless externally guarded
     (finding 3c) — who calls slot 1, and how often, is next step 1.
5. **Receiver on-disk path composition verified** (type-16 block,
   `s6_recv_head.txt`; C owns the drain, K endpoint only): the write
   path is built from three temps — `"working"` (`0x140b85db8`, len 7,
   `0x1408468a8`) and `"/mods_temp/"` (`0x140b157b8`, len 0xb,
   `0x1408468f0`) merged (`0x140846952`/`0x140846969`), then the
   mount-index string `[entry+0x10]` appended with **no separator**
   (memcpy at `[temp+len]` offset, `0x1408469c8`, len+1 from
   `[entry+0x18]`), then the append helper `0x14017b9a0` adds the
   entry string at +0x20 (`0x1408469e1`). Decompress (`0x14021cf70` at
   `0x140846a78`), KB counter incremented from the decompressed length
   (`0x140846a83`) **before** the write, then
   `0x1401f1320(mgr+8, &path, &data, flag=0)` at `0x140846aa6` — so
   bytes land at `<user Stormworks folder>/working/mods_temp/<index><relpath>`
   (flag=0 per session 3). Write failure (al=0) jumps out at
   `0x140846aad` skipping the mount push (but after the KB increment).
   Only on write success **and** `strstr(written_path,"mod.xml")`
   (`0x14099f958` at `0x140846ac1`, literal `0x140b15890`) does it build
   the mount folder — user base via `0x1401f43e0` (`0x140846af7`) +
   `"working/mods_temp/"` + path prefix up to the `mod.xml` hit — and
   push it (single `0x140182970` site `0x140846cb1`).

### Proposed fixes (write-ups only — nothing applied, per GOAL.md)
1. **Swap the capacity in `0x14023de40`** (string-3 steal at
   `0x14023df12–0x14023df2d`): also swap `[temp+0xc]` ↔ `[msg+0x3c]`, or
   zero msg+0x3c and set it from the temp before the swap. One extra
   dword move each way; removes garbage-capacity UB in every MP mod-file
   message. Risk: none (receiver reads buf/len only today).
2. **Don't re-read `.txtr` on every slot-1 call** (`0x1401ad350` path
   branch): after a successful upload, clear `[obj+0x48]` (or set a
   loaded flag) so repeat virtual calls don't re-run `0x1401935c0`
   (full VFS read + decode + GL upload). Why: the branch as written
   leaves the path intact (`0x1401ad403–0x1401ad42f`), so any caller
   that invokes slot 1 per bind/per-frame pays a disk read + TXTR
   decode each time. Risk: if a caller intentionally reloads by
   re-setting the path between calls, clearing len is still safe
   (setter re-fills it); if a caller relies on slot 1 re-uploading
   after a GL context reset, it needs its own invalidation — flag for
   whoever owns the texture lifecycle (next step 1 decides).
3. **`.txtr` validation rejects valid workshop textures**
   (`0x1401935c0` at `0x140193726–0x140193736`): NPOT or non-square
   dimensions fail the whole load (al=1, `0x1401ad350` skips upload
   silently). Proposed: lift the pow2/square checks if
   `0x1401ad6d0`'s upload (and any mip generation keyed on `[out+0x20]`)
   tolerates NPOT (GL2+ does; the check at `0x140193745` on +0x20 must be
   audited first). Risk: medium — only with the upload audit; otherwise
   at minimum log/diagnose the rejection instead of a silent blank
   texture.
4. **Cut the triple path copy in `0x1401935c0`** (copies at
   `0x140193618`/`0x140193688`/`0x1401936f2` exist only because
   `0x140183600` destroys its input): keep the caller's original string
   and pass one sacrificial copy. Same pattern in `0x1401ad350`
   (path temp-copied at `0x1401ad3b6` before the call, again inside
   `0x1401935c0`). Saves 2 alloc+memcpy per texture load. Risk: low.
5. **Type-1 join check allocs 15 MiB on the tick thread**
   (`0x140852395`): size the serialization scratch buffer from the
   actual state (or keep a reusable buffer on the queue object) instead
   of alloc-attempt-halving from `0xf00000` per type-1 entry. Pairs with
   session-5 fix 1 (time-slice case work on the tick). A/F lane to apply.
6. Session-5 fixes (time-slice case 15, log dropped files, dead override
   branch) and session-4 fix 1 (binary MP pipeline) stand unchanged.

### Exact next step for the following session
1. **Who calls texture slot 1, and how often?** Census indirect
   `call [reg+8]` sites on `mm_resource_texture` objects (coordinate
   H's bind path — the texunit helper `0x1401adc90` has 129 E8 sites in
   the 0x14067xxxx draw code per `s6_scan2_out.txt`): determine whether
   `0x1401ad350` runs per-bind/per-frame (then fix 2 above is urgent) or
   first-use only. Also check whether anything clears `[obj+0x48]`
   after load (RIP scan for stores to texture+0x48 is object-relative —
   instead trace slot-1 callers' post-call handling).
2. **`0x140193960` second decoder:** identify the format (calls
   `0x140193d50`/`0x140193f20` after its `0x140183600` read at
   `0x1401939eb`; its two callers) — likely a PNG/other-image path with
   the same 183600-destroys-input pattern.
3. **Menu-state dual-path loaders** `0x14082b630`/`0x14082d910`/
   `0x14082e5b0`: dl source for their `0x140183bc0` calls and what files
   they read/write (they call `0x1401f1900`+`0x1401f1320` in the same
   functions — save/load pairs?).
4. **`0x1401ad6d0` upload audit** (only if fix 3 above is pursued):
   whether NPOT/non-square uploads and the `[out+0x20]` field (mip
   count?) are handled.
5. Slot42 family (`0x1401c37b0` slots +0x150/+0x158/+0x160/+0x178):
   carried over, low priority.

### Symbols/types written this session
- `symbols/SYMBOLS-K.txt`: correction lines for `0x14020f200`/
  `0x14020f2a0` (no file I/O; push types 5/3) and `0x1401b2530`
  (get-or-create dedup via `0x1401b1510`); new entries for `0x14023de40`,
  `0x140b72ee8` (s2c mod-file vtable), `0x1401ad350`, `0x1401ad4a0`,
  `0x1401935c0`, `0x1401b1510`, `0x1401b96a0`, `0x14020c2b0`,
  `0x1401b0740`, `0x140852eb0` (endpoint-only note).
- `types/TYPES-K.h`: session-6 block — deferred-node (0x68) partial
  layout, `mm_resource_texture` partial layout (desc +0x30, type +0x38,
  path +0x40, dims +0x60/+0x64) + its 4-slot vtable, TXTR header-check
  offsets in the `0x1401935c0` out-struct, enqueue-helper cap-swap note
  on `k_mod_file_message_16`.

## 2026-12-08 23:26 UTC — session 7 (texture slot-1 drivers found + failure permanence, WAV loader dissected, menu copy loaders, GL upload/NPOT audit)

### What I looked at this session
- Executed all five session-6 next steps (slot42 again deferred).
  Methods: python PE/.pdata censuses (`scratch/s7_scan.py` →
  `s7_scan_out.txt`: E8/E9 census for 20 targets with pdata attribution,
  vtable/qword/RTTI scans; `s7_scan2.py`: caller census for the resource
  process functions; `s7_indirect.py` → `s7_indirect_out.txt`: corrected
  byte-pattern census for `call [reg+8]` (FF /2 mod01 disp8=8; first
  attempt used mask 0xC7 and found 0 — mask bug, re-run with 0xF8) and
  objdump slices (`s7_wavhelpers.txt`, `s7_audio9550.txt`,
  `s7_upload.txt`, `s7_texunit.txt`, `s7_tex650.txt`, `s7_resboth.txt`,
  `s7_listhelpers.txt`, `s7_create1510.txt`, `s7_19f0.txt`,
  `s7_menu82*.txt`, `s7_1b0640.txt`, `s7_bd750.txt`). GL IAT names
  verified with pefile; float constants verified with `objdump -s`.
  Binary sha256 unchanged (`d854d698…c86e0`). Overlap: D already
  identified the `.wav` branch in `0x1401a9550` (PROGRESS-D session 1) —
  finding 2 is the loader contract/bugs, not the caller; H owns the
  draw-side bind sites (texunit helper), K only records that the bind
  path never calls slot 1.

### Corrections to earlier sessions
- **Session-6 proposed fix 2 (clear `[tex+0x48]` after upload) is
  superseded — the re-read it feared cannot happen in normal flow.**
  Texture slot 1 is driven by the resource-manager process pass, which
  moves the node off the pending list after the first call (finding 1).
  The real defect is the opposite: a *failed* first load is permanent
  because the move-to-done-list is unconditional and slot 1 returns no
  status. Session-6 fix 2's urgency is withdrawn; see session-7 fix 1.
- **TXTR header field `[out+0x20]` is the mip-level count**, not
  "semantics unproven" (TYPES-K session 6): it is the level-loop bound
  in the format-3 upload branch (`cmp` at `0x1401ad9be`). The loader's
  nonzero requirement (`0x140193745`) therefore applies to all formats
  even though only format 3 consumes it. Header byte `[out+4]` is an
  internal-format selector (format 2/3 `cmove` on `[hdr+4]==0`).
- **`0x1401ad130` is move-append, not plain insert** (sessions 5–6
  shorthand): it first unlinks the node from its current list via the
  prev/next/owner fields, then appends to the rcx list. Session-5/6
  call-site analyses are unaffected (targets were correct).

### Concrete findings
1. **Texture slot-1 drivers located; slot 1 runs once per node.**
   `0x1401ad350` has zero direct E8 callers (re-censused). A corrected
   `call [reg+8]` byte census (1254 candidates binary-wide incl. false
   positives) leaves exactly two resource-cluster drivers:
   - `0x1401b1b60` (1024 B; 21 E8 sites): first drains the deferred-event
     ring at `mgr+0x240` via `0x1401b1880` (executes one event per iter
     through event-object slot +0x20 at `0x1401b18ac`, returns progress
     bool) until empty, then for each of 7 (pending→done) list pairs —
     (+0xc0→+0xd8 count+0xd0), (+0x00→+0x18 +0x10), (+0x60→+0x78 +0x70),
     (+0x120→+0x138 +0x130), (+0x180→+0x198 +0x190), (+0x1e0→+0x1f8
     +0x1f0), (+0x288→+0x2a0 +0x298) — pops the head node, calls
     `call [rax+8]` (slot 1) with (node, arg2) e.g. at `0x1401b1bb9`
     (list +0xc0) / `0x1401b1c3e` (+0x00) / `0x1401b1caf` (+0x60) /
     `0x1401b1d29` (+0x120) / `0x1401b1db9` (+0x180) / `0x1401b1e49`
     (+0x1e0) / `0x1401b1ed9` (+0x288), unlinks it inline, and
     move-appends it to the done list via `0x1401ad130` (rcx = done-list
     address, e.g. `0x1401b1c26`). The texture pending list is mgr+0x00:
     `0x1401b1510` searches lists at +0x00/+0x18 and inserts new nodes
     with rcx=mgr (list at +0x00, `0x1401b1690-93`); that pair is loop 2
     (+0x00→+0x18) above.
   - `0x1401b20d0` (1119 B; 14 E8 sites): the combined
     process-and-release variant — slot-2 (`call [rax+0x10]`) +
     remove-and-delete via `0x1401ad1a0` on lists +0xf0/+0x150/+0x1b0/
     +0x210, slot-1 processing on +0xc0/+0x120/+0x180/+0x1e0 (4 sites),
     slot-3 (`call [rax+0x18]`) + ring-free on pointer rings at
     +0x228/+0x168/+0x1c8, tail-jmp to `0x1401b19f0`.
   - Helpers: list struct {head+0, tail+8, count+0x10}; node links
     prev+0x10/next+0x18/owner+0x20. `0x1401ad130(list,node)` =
     unlink-from-old + append-to-tail + count++ (`0x1401ad169` sets
     owner); `0x1401ad1a0(list,node)` = unlink + count-- + tail-jmp
     slot0(node,1) deleting dtor (`0x1401ad1fb`); `0x1401ad0e0` =
     delete-all-then-zero-list. `0x1401b19f0` processes at most one
     deferred event (`0x1401b1920`, slot+0x28) or one slot-2 unload per
     call and returns al=1 iff it did work — a budgeted-step helper.
   - Frequency: `0x1401b1b60`'s 21 sites include app-level
     `0x140897330` (three calls in a row for sub-managers at
     app+0x9150, +0x9a20+8, +0x9a30+8 at `0x140897481/4a9/4d1`) and a
     locked call in `0x14066cbb0` (lock `0x14095ebec` at `0x14066d0a1`,
     process at `0x14066d0b8`, unlock). But every loop is
     `while count!=0`, so repeat calls with drained lists cost only
     count compares; each texture node gets exactly one slot-1 call
     (first pass after creation) because it leaves the pending list.
     The bind/draw path never calls slot 1: texunit helper
     `0x1401adc90` is a pure unit→GL-enum mapper (0x84c0+unit switch,
     `0x1401adcaa-ce6`, H's finding) and draw sites bind the GL name
     at tex+0x28 directly (e.g. H's `0x14067be10`).
   - **Failure permanence (new):** the processor ignores slot 1's
     result (no test after any `call [rax+8]`; slot 1 itself returns
     no status — success and failure merge at `0x1401ad403` cleanup
     with eax from cleanup calls) and move-appends the node to the
     done list unconditionally. A texture whose first load fails
     (missing file, bad magic, NPOT/non-square) therefore stays blank
     for its lifetime: later creates dedup-hit the done-list node in
     `0x1401b1510` and never reinsert it. Slot 1 also bumps a global
     attempt counter `[stats+8]` on every call (`0x1401ad370`, stats
     singleton via `0x1401ad020` at `0x140d07a40`).
   - Desc-branch safety confirmed: `[tex+0x30]` is zeroed after the
     free (`0x1401ad486`), so a repeat slot-1 call on a from-data
     texture is a no-op (path len 0, desc null → early ret at
     `0x1401ad438`). Excluded non-texture slot+8 sites in the cluster:
     `0x1401b0640` is slot 3 of `mm_resource_program` (vtable
     `0x140b14748`, COL `0x140be8048`, TD RVA at COL+12 = `0xcd4738` →
     TD `0x140cd4738`, name `mm_resource_program`); `0x1401bd750`'s two
     slot+8 calls (`0x1401bdad2`/`0x1401bdb06`) are construction-time
     calls on sub-objects (sole E8 caller `0x14089c6a2`), shapes only.
2. **WAV loader `0x140193960` (1007 B) fully dissected — second image/
   audio decoder is a RIFF/WAVE PCM parser.** Sole E8 caller
   `0x1401a97b2` in `0x1401a9550` (D's audio_buffer_load_file `.wav`
   branch); helpers `0x140193d50`/`0x140193f20` have their sole callers
   inside it. Stream struct (arg2 of helpers): {base+0, cursor+8,
   remaining u32+0x10, mode byte+0x14}; both helpers are bidirectional
   field serializers (mode 0: piecewise bounds-checked read
   cursor→out fields; mode≠0: write out→cursor). `0x140193d50` =
   12-byte RIFF header (id[4] at +0..3, size u32 +4, fourcc +8..11);
   `0x140193f20` = 16-byte fmt (format u16+0, channels u16+2, sample
   rate u32+4, byte rate u32+8, block align u16+0xc, bits u16+0xe).
   Loader flow: copy path (because `0x140183600` destroys its input),
   read whole file via `0x140183600` at `0x1401939eb`, stream mode byte
   hard-coded 0 (`0x140193a0e` — the write branches in the inlined
   chunk loop at `0x140193b07` are dead for this construction), read
   RIFF header into a stack temp overlapping the path-string struct,
   require `"RIFF"` (`0x140193a1f-41`) and `"WAVE"` (`0x140193a47-69` —
   the RIFF size field at header+4 is read but never validated), then
   chunk loop (needs ≥8 bytes remaining, `0x140193a72`):
   `"fmt "` (`0x140193b71-8f`) → `0x140193f20`, skip size−16, validate
   format==1 (`cmpw $1,-0x40` at `0x140193bbb`), channels∈{1,2}
   (`movswl`/`lea -1`/`cmp $1` unsigned at `0x140193bc2-cd`), sample
   rate ∈ [22000, 49000] (`lea -0x55f0`/`cmp $0x6978` at
   `0x140193bd2-d8`), bits==16 (`cmpw $0x10` at `0x140193bdf`); stores
   channels→out+0xc, rate→out+0x10, continues loop. `"data"`
   (`0x140193bf5-c07`) → out+8 = declared size, aligned-0x10 alloc of
   declared size, copy, return al=0 (`0x140193d04`). Unknown chunks:
   skip declared size (`0x140193c0c-19`). EOF (<8 remaining) → fail
   (`0x140193c28`); al=1 on every failure (inverted vs `0x1401f1900`).
   All exits free the file buffer and destroy the input path string.
   Out struct: {pcm buf+0, declared data size u32+8, channels u32+0xc,
   sample rate u32+0x10}. Sole caller ignores the return (no test
   after `0x1401a97b2`), pre-zeroes the out struct (`0x1401a9764-7b`)
   and consumes the fields unconditionally (frames = size>>1 mono /
   >>2 stereo at `0x1401a97d9/e3`).
   Sharp edges (all in the loader, evidence above):
   (a) oversized unknown-chunk size: cursor += size and remaining −=
   size with no clamp (`0x140193c12/16`) — remaining (u32) wraps huge,
   loop continues with chunk-id/size reads past the file buffer
   (per-byte guards only decrement);
   (b) oversized fmt-chunk advance: `0x140193f20` reads the full
   16-byte fmt regardless of the declared chunk size, then skips
   (size−16) (`0x140193b9e-b8`) — size<16 wraps the skip;
   (c) truncated data chunk: if declared size > remaining, the copy
   is skipped entirely (`cmp %ebx,%eax; ja 0x140193cd3` at
   `0x140193cb7-cb9`) yet out+8 keeps the declared size and the
   caller uploads the full-size, uninitialised-tail buffer as PCM;
   (d) `data` before `fmt ` is accepted (channels/rate stay 0);
   (e) rate window [22000,49000] silently rejects common valid rates
   (8000/11025/16000/192000) — with the ignored return the caller
   proceeds on a zeroed out-struct.
3. **Menu dual-path loaders are missions-working vehicle-file copiers
   (session-6 step 3 closed for all three).** Common template: type==4
   → `0x1401f1900` flag=0 (text `"r"`), else temp-copy path +
   `0x140183bc0` dl=(uint8)type; then the bytes are copied to a fresh
   aligned buffer (or passed through when len==0) and written back via
   `0x1401f1320` flag=0 to a `data/missions_working/vehicle_%u.xml`
   destination under the user folder. **Neither read's return value is
   tested in any of the three** (no test after `0x14082b9ed`/`0x14082ba8c`,
   `0x14082db60`/`0x14082dc63`, `0x14082e757`/`0x14082e7f9`), so a
   failed/missing source still triggers the write with len 0 —
   truncating the destination vehicle file. Per function:
   - `0x14082b630` (1995 B; sole caller `0x140826cbe` in `0x140824490`):
     type = r9d arg (saved slot `[rbp+0xe8]`; `cmp $4` at `0x14082b9d2`,
     `movzbl %dil` dl at `0x14082ba85`). Loops the entry ring at
     this+0xb85f8 (cap+0xb8600/head+0xb8604/count+0xb8608), entries
     with `[entry]==3` (`0x14082b76c`). Source path temp at `[rbp+0x40]`
     built from the arg strings plus a `vehicle_%u.xml` name formatted
     from `[entry+0x78]` (`0x14017c2c0` at `0x14082b83b`, literal
     `0x140ba3520`); dest at `[rbp-0x68]` built from
     `"data/missions_working/"` (`0x140b13ca0` at `0x14082b8da`) +
     `vehicle_%u.xml` (append at `0x14082b93b`). Write at `0x14082bae3`.
     Also stores dest-len at entry+0x138 and dword 4 at entry+0x140
     (`0x14082b9a3/a9` — presumably "dest is user-folder type 4").
   - `0x14082d910` (1374 B; callers `0x14082820b`, `0x140828cf6`):
     type = r8d arg is the *entry* type (proceeds only if ==3,
     `0x14082da03`); the *file* type is the object dword at
     this+0xb9260 (`cmp $4` at `0x14082db42`, `movzbl` dl at
     `0x14082dc51`). Allocates a 0x178 entry (`0x14095ca68` at
     `0x14082d959`, ctor `0x1405cf640`), pushes it into the ring at
     [this+0xb86d8], id = [this+0xb8610]++ → entry+0x78
     (`0x14082d9b0-bc`). Dest = `"data/missions_working/"` +
     `vehicle_%u.xml` (append at `0x14082da8f` into the `[rbp-0x11]`
     string, also copied into entry+0x130 at `0x14082dac0-dae7`, dword
     4 at entry+0x140 `0x14082daf6`). Source = string at this+0xb9250.
     Flag bytes this+0xb9264/b9265 copied to entry+0x149/+0x14a
     (`0x14082db01-16`) and gate a post-write second path build
     (`0x14082dc76`, replace `.xml`→`/` via `0x14017bcd0` at
     `0x14082dca1`). Write at `0x14082dbfb`.
   - `0x14082e5b0` (2032 B; sole caller `0x1408274f6` in `0x140824490`):
     entry from `0x1405cf990(this+0xb85f0, r8d)` must have `[entry]==3`
     (`0x14082e60e`). Dest = same literals (append at `0x14082e6a0`
     into `[rbp-0x48]`, copied to entry+0x130, dword 4 at +0x140).
     Source string = r9 arg (kept in r12, `0x14082e5dd`); file type =
     stack arg `[rbp+0x140]` (`cmp $4` at `0x14082e73f`, `movzbl %r14b`
     dl at `0x14082e7f2`). Write at `0x14082e853`, then the function
     goes on to parse the vehicle (`0x1404be240` at `0x14082e941`,
     `0x1404c4010` at `0x14082e9ae`) from the in-memory buffer — the
     read+rewrite happens before parsing, regardless of parse outcome.
4. **GL upload `0x1401ad6d0` (1457 B) audited; NPOT verdict: upload is
   ready, loader gate is the only blocker.** Args rcx=texture,
   rdx=decoded hdr (dims stored tex+0x60/+0x64 at `0x1401ad6f6/fd`).
   `glGenTextures(1,&tex+0x28)` unconditionally (`0x1401ad709`, IAT
   `0x140a97708`) — overwrites any existing name without deleting it
   (leak on re-upload; unreachable in normal once-per-node flow).
   `glActiveTexture(0x84c0)` via GLEW ptr `0x140ceb7a0` (`0x1401ad714`),
   `glBindTexture(0xde1,[tex+0x28])` (`0x1401ad722`). Filter/wrap from
   tex fields: +0x50 mag, +0x54 min, +0x58 wrap. Mode 0 uses
   `glTexParameteri` with 0x2600 NEAREST (`0x1401ad75a`/`0x1401ad7b5`);
   mode≠0 uses `glTexParameterf` with float enum values — 9729.0f =
   0x2601 LINEAR (const `0x140bb4d38`), 9987.0f = 0x2703
   LINEAR_MIPMAP_LINEAR (const `0x140bb4d40`, min-mode 2), wrap
   10497.0f = 0x2901 REPEAT (`0x140bb4d48`) / 33071.0f = 0x812F
   CLAMP_TO_EDGE (`0x140bb4d9c`) — verified via `objdump -s`; this is
   correct GL usage, not a bug. If tex+0x54≠2, BASE_LEVEL (0x813d) is
   pinned to 0 (`0x1401ad731`). Anisotropy (only if caps version >1,
   getter `0x1401ad2f0`): `glGetIntegerv(0x821d)`, extension scan via
   GLEW `glGetStringi` ptr `0x140ce77b8` for
   `"GL_EXT_texture_filter_anisotropic"` (`0x140b87ab0`,
   `0x1401ad840-85a`), then MAX_ANISOTROPY (0x84fe) =
   min(`glGetFloatv(0x84ff)`, caps) via `glTexParameterf`
   (`0x1401ad870-8a2`).
   Format dispatch on `[hdr]` (`0x1401ad8a8`): fmt1 → `glTexImage2D`
   internalformat 0x1903/format 0x1903/type 0x1401 (`0x1401adb9f`),
   stats += w·h; fmt2 → internal = `[hdr+4]==0 ? 0x1908 : 0x8c43`
   (`cmove` at `0x1401ad9a9`/fmt3 twin), format 0x1908, type 0x1401,
   stats += w·h·4 (`shl $2` at `0x1401ad46`); fmt3 → per-level
   compressed upload through GLEW ptr `0x140ceb810`
   (`glCompressedTexImage2D` shape) with internal `[hdr+4]==0 ?
   0x83f3 : 0x8c4f`, levels = `[hdr+0x20]`, level buffer/size from the
   wrapper ring at hdr+0x10 (index `(head+level)%cap`, div at
   `0x1401ad9e6`), stats += wrapper sizes; fmt5 → `glTexImage2D`
   internal 0x881a, format 0x1908, type 0x1406 (`0x1401ad8fd-924`),
   stats += w·h·8 (`shl $3` at `0x1401ad996`).
   `glPixelStorei(0xcf5,4)` precedes fmt1/2/5 uploads. After fmt1/2/5
   `glTexImage2D`, the code builds+frees a `"texture"` temp string
   (`0x140b87b48`, len 7) and drains `glGetError` to 0
   (`0x1401ad962-78` and twins) — errors are silently discarded, never
   logged; the fmt3 branch does not drain. If format≠3 and
   tex+0x54==2, GLEW ptr `0x140ce9700` is called with only the target
   (`0x1401adc31` — `glGenerateMipmap` shape) and stats add the
   approximate mip bytes (halving loop `0x1401adc37-54`). Tail:
   unbind via `glBindTexture(0xde1,0)` jmp (`0x1401adc7a`); stats
   `[stats+0x20]` and tex+0xc += bytes (`0x1401adc16-1e`).
   NPOT/square assessment: w and h are passed independently in every
   branch; the fmt3 loop halves each dimension independently with
   max(1,·) clamps (`0x1401ada39-5b`); the GenerateMipmap path is
   size-independent. Nothing in upload requires pow2 or square — the
   sole gate is loader `0x1401935c0`. Caveats: fmt3 is a compressed
   format (block-based; correct sizes for NPOT dims depend on decoder
   `0x140193490`, not opened), and whether the GL context accepts NPOT
   is unproven here — if it does not, the drained `glGetError` hides
   the failure and the texture stays blank (same silent mode as
   finding 1). Slot 2 `0x1401ad650` deletes the GL name
   (`glDeleteTextures(1,&tex+0x28)` at `0x1401ad666`) but does not zero
   tex+0x28 (only tex+0xc at `0x1401ad684`) — moot while slot2 is
   paired with node deletion via `0x1401ad1a0`.

### Proposed fixes (write-ups only — nothing applied, per GOAL.md)
1. **Propagate texture-load failure; don't move failed nodes to the
   done list** (replaces session-6 fix 2). Make slot 1
   (`0x1401ad350`) return a success bool (path branch: loader al==0;
   desc branch: always true after upload) and have the processors
   (`0x1401b1b60` ×7 loops, `0x1401b20d0` ×4) move-append to the done
   list only on success; on failure leave the node pending (retry next
   pass) or move it to a failed state + log once. Why: today a
   transient failure (workshop file mid-download, NPOT rejection)
   bricks the texture for the node's lifetime because dedup returns
   the done-list node forever (finding 1). Risk: retry loop if a
   permanently-bad file stays pending — bound retries or log-and-drop
   after first failure while keeping a distinct failed marker so
   dedup does not silently return a blank texture as "loaded".
2. **Clamp WAV chunk sizes to remaining bytes in `0x140193960`** —
   (a) unknown-chunk skip (`0x140193c0c`): fail if size > remaining
   instead of wrapping the u32 remaining; (b) require fmt size ≥16
   before `0x140193f20` (`0x140193b99`) and clamp the size−16 skip;
   (c) truncated data chunk: copy `min(size,remaining)` and set
   out+8 to the copied count instead of skipping the copy and
   reporting the declared size (`0x140193cb7`). Why: malformed/
   workshop WAVs currently cause OOB heap reads in the chunk walker
   and garbage-PCM uploads. Risk: none for well-formed files.
3. **Don't rewrite the missions-working destination when the source
   read failed** (all three menu loaders): test the read result/len
   before the `0x1401f1320` write (`0x14082bae3`, `0x14082dbfb`,
   `0x14082e853`). Why: a missing/unreadable source currently
   truncates `vehicle_%u.xml` in `data/missions_working/` to empty.
   Risk: none — successful reads are byte-identical.
4. **Lift the TXTR pow2/square gate for uncompressed formats**
   (session-6 fix 3, now with the upload audit done): in
   `0x1401935c0` (`0x140193726-736`) drop the pow2 and w==h checks for
   formats 1/2/5 (upload passes w/h independently; GenerateMipmap
   path is size-independent). Keep or separately audit fmt3 (decoder
   block-size computation in `0x140193490` not opened). Pair with
   logging the drained `glGetError` values in `0x1401ad6d0` instead of
   discarding them, so an NPOT-rejecting context is diagnosable.
   Risk: medium — only the fmt3/GL-version caveats above.
5. Session-6 fixes 1 (cap swap in `0x14023de40`), 3 (as amended by
   fix 4), 4 (triple path copy in `0x1401935c0`), 5 (15 MiB type-1
   alloc) and earlier sessions' fixes stand unchanged.

### Exact next step for the following session
1. **TXTR decoder `0x140193490`** (called by `0x1401935c0` at
   `0x1401936d9`): how level buffer sizes are computed per format —
   decides whether fmt3 NPOT is safe under fix 4, and what `[hdr+0x20]`
   (mip count) the file supplies vs what the ring holds.
2. **`0x1401b1f60`/`0x1401b19f0` caller contexts:** who drains the
   slot-2 lists (only 2 E8 sites for `0x1401b1f60`) — determines
   texture-node lifetime/deletion pairing with slot 2's non-zeroed GL
   name.
3. **WAV caller fallout (coordinate D):** when `0x140193960` fails,
   `0x1401a9550` proceeds on the zeroed out-struct (rate 0, format
   MONO16 default) — D owns the caller; K's loader fixes (session
   fix 2) are the K-side half.
4. **Menu loaders' post-write paths:** `0x14082b630` tail call
   `0x14082c6b0` and the `0x1401f1fa0` calls at `0x14082bd1e`/
   `0x14082dd77`/`0x14082eac4` (all three) — likely the
   thumbnail/preview or spawn step; K endpoint only if it does file
   I/O. Also confirm entry+0x140 dword-4 semantics against worker
   C/I's entry layouts before naming it in TYPES.
5. Slot42 family (`0x1401c37b0` slots +0x150/+0x158/+0x160/+0x178):
   carried over, low priority.

### Symbols/types written this session
- `symbols/SYMBOLS-K.txt`: new entries for `0x140193960`
  (`load_wav_file`), `0x140193d50`/`0x140193f20` (stream serializers),
  `0x1401b1b60`, `0x1401b20d0`, `0x1401b19f0`, `0x1401ad130`,
  `0x1401ad1a0`, `0x1401ad0e0`, `0x1401ad6d0`
  (`mm_resource_texture::upload_decoded_texture_to_gl`),
  `0x14082b630`, `0x14082d910`, `0x14082e5b0`, and data label
  `0x140b14748` (`mm_resource_program` vtable).
- `types/TYPES-K.h`: session-7 block — `k_mm_resource_list` +
  node link fields (prev/next/owner), manager pending/done list-pair
  offsets, `k_wav_out` and `k_stream_desc` layouts, TXTR hdr+4
  selector / hdr+0x20 mip-count corrections.

## 2026-12-08 23:31 UTC — session 8 (TXTR serializer chain closed, resource unload drivers, WAV caller fallout, directory-copy helper + entry+0x140, geometry slot1 negative)

### What I looked at this session
- Executed all five session-7 next steps (slot42 again deferred).
  Methods: objdump slices (`scratch/s8_*.txt`: TXTR head
  `0x140193490`+header `0x1401937f0`, tail `0x1408f43e0`, blob
  serializer `0x140188f40`, ring clear `0x1408da7d0`, upload re-read
  `0x1401ad6d0`, texture slot1 `0x1401ad350`, resource cluster
  `0x1401b1800-0x1401b2530`, teardown `0x1401b2e90`/`0x14089cc1a`,
  tick body `0x1408e08d0`, WAV caller `0x1401a9550`, directory copy
  `0x1401f1fa0` full 3515 B, menu tails `0x14082bae0-0x14082c909`,
  mesh vtable slot1 `0x1401afb40`, `load_txtr` caller windows
  `0x1402c1e20`/`0x140560dc0`) plus python censuses
  (`s8_scan_out.txt`: E8/E9 + pdata attribution for 16 targets;
  `s8_meshlea_out.txt`: lea-literal census; COL scan for
  `mm_resource_geometry`; literal reads). Binary sha256 unchanged
  (`d854d698…c86e0`). Overlap: C/H own tick-body semantics
  (`0x1408e08d0` selector map) and texunit/bind path — K records
  only the resource-processor call endpoints; D owns the WAV
  caller `0x1401a9550` (finding 3 is the K-side fallout contract);
  A owns the save-thread caller of `0x1401f1fa0` (endpoint only).

### Corrections to earlier sessions
- **`0x140193490` is not a decoder; it is a stream-serializer head**
  (session-7 next step 1 premise). No level sizes are computed
  anywhere: each level is an opaque `u32 length + raw bytes` blob
  (finding 1). Session-6/7 fix wording ("decoder `0x140193490`
  not opened" / fmt3 NPOT safety) is now answerable: there is no
  decoder-side block-size math to audit.
- **`[hdr+0x20]` is the level-ring count**, the `count` field of
  the pointer ring at hdr+0x10 (items+0x10/cap+0x18/head+0x1c/
  count+0x20), not a separate mip-count field (sessions 6–7 TYPES
  wording). The loader's nonzero check (`0x140193745`) and the
  fmt3 upload loop bound (`0x1401ad9be`) both read that count.
- **Session-7 finding 1's deferred-ring description refined:**
  `0x1401b1920` (used by `0x1401b19f0`/`0x1401b1f60`) operates on
  the ring at **mgr+0x270** (base mgr+0x240 + 0x30 slot), executes
  slot+0x28 and deletes the event; the ring at mgr+0x240 itself
  is the `0x1401b1880` ring (slot+0x20, result moved to ring at
  mgr+0x258). Session-7's "one deferred event via `0x1401b1920`"
  stands, with the ring offset corrected.
- **Session-7 WAV caller summary refined:** on channels==0 or >2
  the caller does **not** set the frames field at all (finding 3);
  "frames = size>>1/>>2" applies only to the channels==1/2 branches.

### Concrete findings
1. **TXTR format + serializer chain fully closed.**
   File layout: 8-byte header (`0x1401937f0`: magic + u32 version
   ==3), then the decode-out serializer `0x140193490` reads, in
   order: u32 `format` (+0x00, only if remaining>=4 else 0 left in
   out), u8 selector (+0x04) **normalized to `(byte==1)` bool**
   (`sete` at `0x1401934e8`) — any byte other than 1 collapses to
   0, u16 width (+0x06), u16 height (+0x08), then tail-jmps to
   `0x1408f43e0` (`0x1401935b1`) with (stream, out+0x10). Short-stream
   fields retain caller-out contents (zeroed in `0x1401ad350` at
   `0x1401ad37d-398` and in `0x140560dc0` at `0x140560dfc-18`/
   `0x140560f1c-38`; persistent object fields in `0x1402c1e20`,
   no zeroing in that slice).
   `0x1408f43e0` (347 B, sole E9 site): read mode clears the ring
   via `0x1408da7d0` (`0x1408f440b`), reads u16 level count
   (remaining>=2 at `0x1408f4419`; short path loads the count from
   stack slot `0x40(%rsp)` at `0x1408f4451`, never written on that
   path in this function), bails to epilogue if `(count-1) >
   0x7fff` unsigned (`0x1408f4456-4461`, i.e. count 0 or >32768),
   then loops count times: alloc 0x10 wrapper zeroed, call blob
   serializer `0x140188f40`, ring-push (grow `0x1408e2260`, index
   `(head+count-1)%cap` div at `0x1408f44c7`). Write mode is the
   mirror (count truncated to u16 at `0x1408f44d9`).
   `0x140188f40` (219 B) per level: read u32 declared size (0 if
   remaining<4); if size != current len, free old buf and
   aligned-alloc 0x10 of the **declared** size (`0x140188fa3`)
   and store len=size **before** the remaining check; memcpy
   only if remaining>=size (`0x140188fae-b1` → `0x1409a1120` at
   `0x140188fbf`), otherwise the wrapper keeps declared len over
   an uninitialised buffer. No caller checks a stream error:
   `0x1401935c0` validation is only format 1..5, pow2 dims,
   w==h, nonzero, ring count !=0. Upload: formats 1/2/5 use only
   wrapper `(head+0)%cap` (`0x1401ad8de`/`0x1401ada83`/
   `0x1401adb60` div-by-cap), fmt3 loops all wrappers passing
   wrapper len as the compressed-size arg (`0x1401ad9f5-f8`).
   So a TXTR whose header is intact but whose level data is
   truncated passes validation and uploads uninitialised bytes;
   a header-truncated file fails only because zeroed outs give
   w/h==0. Count is capped at 32768, but each short level still
   allocation-attempts its declared size.
2. **Resource unload/slot-1 drivers (session-7 step 2 closed).**
   Manager groups are stride-0x60 (pending+0x00, done+0x18,
   unload+0x30, pointer-ring+0x48) at bases 0x00 (texture,
   inserted by `0x1401b1510`), 0x60, 0xc0, 0x120, 0x180, 0x1e0,
   0x288; unload lists drain in order +0xf0,+0x30,+0x90,+0x150,
   +0x1b0,+0x210,+0x2b8 (base+0x30 each).
   - `0x1401b1f60` (358 B, exactly 2 E8 sites): drains ring270
     via `0x1401b1920` loop (`0x1401b1f70-81`), then fully drains
     every unload list: slot2 (`call [rax+0x10]`) + `0x1401ad1a0`
     delete (`0x1401b1f83-a7` and twins). Sites: tick sel4
     (menu) at `0x1408e09f9` on `[inner+0x9a30]+8`, immediately
     before `0x1401b1b60` on the same manager at `0x1408e0a0d`;
     and state-teardown switch block `0x14089cc1a` at
     `0x14089cdc7` on `[inner+0x9a20]+8`, after `0x1401b2e90`
     and before deleting the state object. Texture unload list
     is mgr+0x30.
   - `0x1401b19f0` (367 B, 2 sites): one ring270 event via
     `0x1401b1920` (rcx=mgr+0x240 at `0x1401b19f9`), else one
     slot2 unload from the lists above in order; sites are the
     tail-jmp from `0x1401b20d0` (`0x1401b252a`) and the tick
     sel1 busy loop at `0x1408e0e4b` (repeats while returns true
     and elapsed <10 ms, `cmp $0xa` at `0x1408e0e2f`/`0x1408e0e5b`,
     on `[inner+0x9a20]+8`). Because `0x1401b20d0`
     already fully drains unload lists +0xf0/+0x150/+0x1b0/+0x210
     before its tail-jmp, the one-step in game modes effectively
     services ring270 events and unload lists +0x30 (texture)/
     +0x90/+0x2b8, one per call.
   - `0x1401b2e90` (teardown, preceded the `0x1401b1f60` call
     above): pops ring258 elems into ring270 (pop `0x1408d2320`
     at `0x1401b2ed4`, push loop `0x1401b2f03-2f1c`), frees the
     pointer-ring items at mgr+0x108, walks/deletes list nodes
     directly via slot0 — endpoint only, full semantics open
     (next step 2). C/H already mapped the tick selector branches
     calling `0x1401b20d0` (5 sites in `0x1408e08d0`); K adds
     only that menu mode (sel4) is the sole tick branch using
     the full-drain `0x1401b1f60`+`0x1401b1b60` pair.
3. **WAV caller fallout on loader failure (coordinate D).**
   Caller `0x1401a9550` pre-zeroes the out struct (`0x1401a9764-6c`),
   calls `0x140193960` at `0x1401a97b2` and ignores `al`. It then
   stores size (`[rbp+0x1f]`) to obj+0xc unconditionally
   (`0x1401a97b7-bb`); channels==1 → format 0x1101, frames =
   size>>1 to obj+4 (`0x1401a97de-e3`); channels==2 → 0x1103,
   size>>2; **channels==0 or >2 → format stays 0x1101 and obj+4
   (frames) is not written at all** (`jne 0x1401a97e7` skips it,
   retaining the object's previous value). Rate (`[rbp+0x27]`,
   0 on any validation/parse failure) goes to obj+8 and to the
   `alBufferData` freq stack arg (`0x1401a97e7-f2`, call via IAT
   `0x140a97790` at `0x1401a97fc` with size in r9). valid byte
   obj+0x10 is set to 1 before the `alGetError` test
   (`0x1401a9817`); on error the buffer is deleted and valid
   cleared (`0x1401a9826-3a`), so a freq-0 / null-data upload
   ends invalid only if the OpenAL implementation sets an
   error. The truncated-data-chunk case (session-7 finding 2c)
   reaches `alBufferData` with declared size over an
   uninitialised-tail buffer at the parsed rate.
4. **Directory-copy helper `0x1401f1fa0` dissected (3515 B, 9 E8
   sites) — menu post-write step identified.** Signature
   `(mgr, src_rel /*rdx*/, dst_rel /*r8, narrow k_string16*/,
   src_type /*r9d*/, dst_type /*stack*/) -> al`. Both paths are
   resolved first: type==4 → user base `0x1401f43e0` + concat
   (src at `0x1401f20ce`, dst type from stack `[rbp+0x200]` at
   `0x1401f2170`), else VFS `0x140182dd0` (`0x1401f2054`/
   `0x1401f219b`); backslashes converted to slashes in both
   wides (`0x1401f22c0`/`0x1401f22f7` loops). Status via
   `0x1401f0140` at `0x1401f2471`: status field0==1, or
   field0==0 with subfield `[+8]!=0` (throw via `0x1401f0140`'s
   error path at `0x1401f2cdd`), → mount-signal + return 0
   (`0x1401f24ee-f6`); other values (2 = directory by the
   std::filesystem-shaped dispatch; enum names not claimed)
   proceed. Collection uses a recursive directory iterator
   (error literal `"recursive_directory_iterator::
   recursive_directory_iterator"` at `0x140b92a38`, thrown at
   `0x1401f2d22`; per-entry status value 3 takes the special
   branch at `0x1401f2777`, other unsupported statuses throw
   `"status"` `0x140ae26b4` at `0x1401f2d32`); collected entry
   paths are pushed as narrow strings into a local ring
   (stride 0x20 slots, `0x1401f26bc` grow). Copy loop per file:
   mount-wait gate (`0x1401f28c8`), relative path = entry
   substring from src length (short entry throws at
   `0x1401f2d55`), dst join via `0x1408f6dd0` (`0x1401f29a6`),
   `ensure_parent_directory_exists` `0x1401f3f50` at
   `0x1401f2a76`, then whole-file copy: `fopen_s(src,"r")`
   (mode `0x140b8511c` at `0x1401f2aa2`, call `0x1409afc4c` at
   `0x1401f2ab1`), fseek-END/ftell 32-bit, fread_s exact-size
   checked (`0x1401f2b31`), `fopen_s(dst,"w")` (mode
   `0x140b85100` at `0x1401f2b61`), fwrite return ignored
   (`0x1401f2b89`). Sharp edges: (a) **text modes for every
   file** — CRLF content fails the fread_s size check and the
   file is silently skipped, LF-only binary gets CRLF-expanded
   on write; (b) **empty files are never created at dst**
   (size==0 skips the read at `0x1401f2af1` and the write gate
   `test %ebx,%ebx; je` at `0x1401f2b46`); (c) every per-file
   failure (open/read/write) is silent and the function still
   returns 1 (`mov $1,%dil` at `0x1401f2c29`) whenever the copy
   phase completes; (d) the mount-wait gate is taken at least
   five times per call plus once per file. Menu callers ignore
   the return; the save-thread caller stores it (finding 5).
5. **Menu post-write accessory-directory copy + entry+0x140.**
   All three menu loaders, after writing
   `data/missions_working/vehicle_%u.xml`, copy the vehicle
   accessory directory when enabled: in `0x14082b630` the gate
   is entry bytes +0x149/+0x14a either nonzero (`0x14082bb0c`
   jne / `0x14082bb15` je-skip), src dir = arg string at
   `[rbp+0xe0]` + `"/"` + formatted `"vehicle_%u/"`
   (`0x140b13d38`, id = entry+0x78) built at `0x14082bb1b-bfa`,
   dst dir = `"data/missions_working/"` (`0x140b13ca0`) +
   `"vehicle_%u/"` at `0x14082bc59-cc7`, then `0x1401f1fa0` at
   `0x14082bd1e` with src_type = `[rbp+0xe8]` and dst_type
   stack = `[entry+0x140]` read at `0x14082bd00`; return ignored
   (nop at `0x14082bd23`). `0x14082d910` (flags copied from
   `this+0xb9264/65` to entry+0x149/14a, session 7) and
   `0x14082e5b0` do the same copy with imm dst_type 4
   (`0x14082dd5d`/`0x14082eaae`) at `0x14082dd77`/`0x14082eac4`.
   Entry fields (0x178 alloc): **+0x130 k_string16 dest
   relpath** (len +0x138), **+0x140 int32 dest_file_type = 4**
   (imm stores at `0x14082b9a9`, `0x14082daf6`, `0x14082e70e` —
   the three loaders; read back only in `0x14082b630` above),
   +0x149/+0x14a copy-dir enable bytes. No C/I entry-layout
   coverage of these offsets was found (grep this session), so
   this is the naming of record. Tail call `0x14082c6b0`
   (601 B; callers also `0x140816ce5`, `0x14082461b`) contains
   **no file I/O** (calls `0x14025c640`×2, `0x14064b0b0`,
   `0x140250a30`, `0x140246f00`, `0x14066bf80`): it frees
   strings hanging off `[this+0xb8bc8]`, lowercases a copy of
   the string at this+0xb85c8 (A–Z `sub $0x20` loop at
   `0x14082c844-85b`), then calls `0x14066bf80` per entry of
   the ring at this+0xb85f8. Save-thread caller (A lane,
   endpoint only): `c_game_save_thread_task` at `0x1405f5b8a`
   copies src `"working"` (`0x140b85db8`) type 4 → dst type 4
   and stores the return byte to task+0x168 (`0x1405f5b8f`) —
   so text-mode/empty-file drops in finding 4 also apply to
   the save working-copy; coordinate with A.
6. **`.mesh` loader recon (negative/starting points).** There
   is no `mm_resource_mesh` RTTI class. `mm_resource_geometry`
   (TD `0x140cd9048`, COL `0x140bf5498`, vtable `0x140b16ac0`:
   slots `0x1401b1800`/`0x1401afb40`/`0x1401afb80`/
   `0x1401afbf0`) slot1 `0x1401afb40` contains only GLEW-global
   calls + the stats getter — no file helpers, so it is not
   the `.mesh` file loader. Static mesh-name literals are
   referenced by lea at `0x1406b22c7` (rock_seabed_big_01,
   VA `0x140b00b40`) and `0x1406b257c`/`0x1406e167d`
   (fir_tree.mesh, VA `0x140b01448`; off-by-one census twins
   are false positives) — definition-table builders. The
   name→file-read path from those tables is next step 1.

### Proposed fixes (write-ups only — nothing applied, per GOAL.md)
1. **Bounds-check the TXTR stream chain** — in `0x140188f40`
   read mode, verify `remaining >= 4` for the size and
   `remaining >= size` before allocating/copying; on short
   stream set len 0 and mark the stream failed. In
   `0x1408f43e0`, bail (no levels, failed stream) when
   remaining < 2 for the count field instead of using the
   unwritten stack slot at `0x1408f4451`, and propagate stream
   failure to `0x1401935c0` validation. Why: today tail-
   truncated workshop TXTRs pass validation (intact header,
   count>=1) and upload uninitialised/declared-length buffers
   (finding 1). Risk: low — well-formed files unaffected.
2. **Binary modes in the directory copy** (`0x1401f1fa0` copy
   loop): `"rb"`/`"wb"` in place of `"r"`/`"w"` at
   `0x1401f2aa2`/`0x1401f2b61`. Covers save working-copy and
   mission vehicle accessory copies (finding 4/5), extending
   session-4 fix 1 to this helper. Why: text mode silently
   drops CRLF-containing files and CRLF-expands LF binary.
   Risk: low — copied XML/Lua keeps identical bytes; readers
   tolerate either newline form.
3. **Create empty files in the directory copy:** when src
   size==0, still create the dst file (empty) instead of
   skipping at `0x1401f2b46`. Pair with fix 2. Risk: none.
4. **WAV caller result check (D-owned caller, K endpoint):**
   test `al` after `0x1401a97b2` in `0x1401a9550`; on failure
   skip `alBufferData`, delete the generated buffer, leave
   valid=0, and zero frames in the channels-not-1/2 branch
   (`0x1401a97e7`). Why: today failure falls through to a
   freq-0 upload whose invalid/valid outcome depends on the
   OpenAL implementation (finding 3). Risk: none for valid
   WAVs.
5. **Budget the menu-mode full drains:** tick sel4 calls
   `0x1401b1f60` (all unload lists + ring270) and
   `0x1401b1b60` (all pending slot1 loads) unconditionally
   (`0x1408e09f9`/`0x1408e0a0d`). Cap per-tick work (e.g. reuse
   the `0x1401b19f0` one-step/10 ms pattern already used in
   sel1) so returning to menu with many textures queued does
   not hitch on one frame. Design-level; C/H tick owners to
   apply. Risk: deferred slot1 loads already tolerate
   arbitrary delay (they are pull-based), ordering per list
   must be preserved.
6. **Amend session-7 fix 4 (TXTR gate):** with finding 1 the
   decoder side is proven computation-free (opaque blobs), so
   lifting pow2/square for formats 1/2/5 needs only the GL
   audit already done; fmt3's per-level sizes come from the
   file verbatim, so NPOT dims only change the w/h args to
   `glCompressedTexImage2D`. Remaining risk is purely whether
   the GL context accepts NPOT — pair with logging the drained
   `glGetError` values (session-7 wording stands).
7. Sessions 2–7 fixes not amended above stand unchanged.

### Exact next step for the following session
1. **`.mesh` file loader hunt:** start from the lea sites in
   finding 6 (`0x1406b22c7`, `0x1406b257c`, `0x1406e167d`) —
   trace the mesh-name string into its definition struct,
   then find the reader (candidate helpers `0x140183600`/
   `0x140183bc0`/`0x140194070` family). Coordinate H
   (geometry/draw lane); K needs only the disk-read endpoint
   and any per-frame re-read pattern.
2. **`0x1401b2e90` teardown semantics + ring258→ring270 mover:**
   census ring258 pushes (ring base mgr+0x258) outside
   `0x1401b1880`/`0x1401b2e90` to find the normal-flow mover;
   this closes texture-node lifetime (pending→done→unload→
   delete) pairing with slot2's non-zeroed GL name.
3. **Directory-copy status helper `0x1401f0140`:** identify
   its return struct (field0 enum values 0/1/2/3 observed in
   `0x1401f1fa0`) only if needed for the save-copy return
   semantics at task+0x168 (coordinate A); otherwise skip —
   STL identity is not K-critical.
4. Slot42 family (`0x1401c37b0` slots +0x150/+0x158/+0x160/
   +0x178): carried over, low priority.

### Symbols/types written this session
- `symbols/SYMBOLS-K.txt`: new entries for `0x140193490`,
  `0x1408f43e0`, `0x140188f40`, `0x1408da7d0`, `0x1401937f0`,
  `0x1401b1880`, `0x1401b1920`, `0x1401b1f60`, `0x1401f1fa0`,
  `0x14082c6b0`, `0x140b16ac0`, `0x140cd9048`; correction/
  addendum lines for `0x1401935c0`, `0x1401b19f0`,
  `0x14082b630`.
- `types/TYPES-K.h`: session-8 block — `k_txtr_decoded_hdr_s8`
  (level ring at +0x10, selector byte normalized to bool),
  `k_data16_ptr_ring`, `k_level_blob_wrapper`, manager group
  stride-0x60 layout + deferred rings 240/258/270, mission
  entry dest fields (+0x130/+0x140/+0x149/+0x14a), and the
  `0x1401f1fa0` signature note.

## 2026-12-09 00:58 UTC — session 9 (.mesh loader found via named-entry chain, geometry slots GL-only, ring258→270 teardown-only, 1ba790 negative)

### What I looked at this session
- Executed session-8 next steps 1–2 (step 3 status helper skipped as
  non-K-critical; step 4 slot42 again deferred). Found and reused the
  prior interrupted attempt's scratch (`scratch/s9_*.txt`, 00:08–00:10,
  no PROGRESS entry was appended by it) as starting evidence, then
  re-verified every load-bearing claim below with fresh objdump slices
  (`scratch/s10_20f8a0.txt`, `s10_2106f0_full.txt`, `s10_cluster.txt`,
  `s10_ring258.txt`) and fast byte-find censuses (`bytes.find` loop over
  E8/E9 rel32; the earlier numpy attempt failed — no numpy module).
  Cross-checked the parser layout against the shipped asset
  `game/rom/meshes/unit_cube_centred.mesh` (821 B) field by field.
  Binary sha256 unchanged (`d854d698…c86e0`). Overlap: H owns geometry
  slot 3 (`mm_resource_geometry::upload_if_changed`, SYMBOLS-H) and the
  draw/bind path — finding 3 is the K-side negative (no slot reads
  files); H/C own tick selector semantics (`0x1408e08d0` endpoints
  only here).

### Corrections to earlier sessions
- **The `.mesh` file loader is not in any `mm_resource_geometry`
  slot and not `0x1401ba790` (the s9 scratch's "meshload" label).**
  All four geometry slots are GL-only (finding 3). `0x1401ba790`/
  `0x1401ba990` are in-memory builders: none of the 43+6 caller
  functions contains any file helper (census this session), callers
  pass a `data16` from an object field (e.g. `lea 0x58(%rbx),%r8` at
  `0x140246ce8`), and their sub-parser `0x1401ba080` is a UTF-8
  `<tag>` tokenizer (`cmp $0x3c`/`$0x3e` at `0x1401ba1bb`/`0x1401ba306`,
  binary-search lookups `0x1401b9630`/`0x1401b8d90`) — it cannot parse
  binary `.mesh` data. Session-8 finding 6's closing question is
  answered by finding 1 instead.
- **Session-8 TYPES note "normal-flow 258->270 mover not yet
  identified"** now has a bounded negative answer (finding 4): no
  normal-flow mover was found; the only identified mover is the
  teardown function `0x1401b2e90`.

### Concrete findings
1. **`.mesh` load chain: definition builders → `0x14020f8a0`
   (get-or-create named mesh entry) → `0x1402106f0` (mesh file
   parser), loaded eagerly at registration.**
   - `0x14020f8a0` (467 B; **559 E8 sites** binary-wide): args
     `(mgr, arg2, name_str16, holder_r9)`. Early-out if the holder
     already has an entry (`mov (%r9),%rax; cmpq $0,(%rax); jne` at
     `0x14020f8c5–d1`). Dedup search over the pointer ring at
     `mgr+0x18` (items+0x18/cap+0x20/head+0x24/count+0x28) matching
     the string at entry+0x48/len+0x50 (`memcmp 0x1409a1850` at
     `0x14020f910`); a hit appends a wrapper via `0x1408ec660`
     (`0x14020fa59`) and **does not reload**. A miss allocs a 0x58
     entry (zeroed at `0x14020f952–990`), copies the name into
     entry+0x48, wraps it (0x10 wrapper, `0x1408ec660` at
     `0x14020f9b5`), calls the mesh loader (`0x14020fa06`, return
     ignored — no test before the ring push at `0x14020fa37–52`),
     then pushes the entry into the mgr ring.
   - `0x1402106f0` has **exactly one E8 site** binary-wide
     (`0x14020fa06`), so this chain is the only `.mesh` file entry
     point found.
   - Callers are definition-table builders registering literal paths
     into definition-struct fields: `0x1406b20c0` ×384,
     `0x1406df570` ×72, `0x14031c0b0` ×53, `0x1407cca80` ×22 (census).
     Pattern at each site (verified at all three session-8 lea
     sites): literal → temp string (`0x14017b4a0`) →
     `0x14020f8a0(mgr, arg2, &temp, defstruct+off)` →
     destroy temp. E.g. `meshes/undersea_assets/rock_seabed_big_01.mesh`
     (`0x140b00b40`) at `0x1406b22c7` → field def+0x78;
     `meshes/trees/fir_tree.mesh` (`0x140b01448`) at `0x1406b257c` →
     def+0x1c0 and at `0x1406e167d` (in `0x1406df570`) → def+0xfc8.
     So `.mesh` files are read **once, eagerly, when the definition
     tables are built** — there is no lazy per-use file read and no
     per-frame re-read on this path.
2. **Mesh parser `0x1402106f0` (1622 B) dissected; layout verified
   against `unit_cube_centred.mesh`.** Copies the path (because
   `0x140183600` destroys its input), reads the whole file via
   `0x140183600(mgr=arg2, dl=5, &temp, &out)` at `0x14021076b`; on
   failure jumps to cleanup (`0x140210d0f`) leaving entry byte+0 = 0.
   On success it sets `[entry+0]=1` at `0x140210778` **before any
   parsing**. The rest is an inlined remaining-guarded stream reader
   (no error flag is ever checked after this point):
   - Skip 4 bytes (magic — **never compared**; loop at
     `0x140210799–7ae`), skip u16 at +4 (`0x1402107b7–c7`; value 7 in
     shipped files — **never validated** either), read u16 group
     count at +6 (`0x1402107ce–d3`; cube: 1 at offset 6).
   - Per group (loop `0x140210810`): read u16 vertex count, skip
     u32, size the group buffer (`0x1408d48f0` at `0x140210843`),
     memcpy `count*0x1c` bytes **only if `remaining >= count*0x1c`**
     (`cmp/ja` at `0x14021084c–4f`); otherwise the allocated buffer
     keeps its declared size uninitialised. Cube check: u16@8=24,
     skip u32@10 (=19), 24×28 B from offset 14 decode as
     pos3f+color-u32+normal3f (first vertex `(0.5,-0.5,0.5,
     0xffffffff, 0,-1,0)`), ending at 686.
   - u32 index count (cube: 36 at 686), alloc `2*count`
     (`0x1402108bd`), memcpy `2*count` bytes if remaining suffices
     (indices verified to end at 762).
   - u16 sub-record count (cube: 1 at 762); ring of stride-0x50
     records allocated via `0x1408d7d30` (`0x140210929`). Entry AABB
     doubles at entry+0x18…+0x40 are initialised to ±DBL_MAX
     (`0x7fefffffffffffff` / `0xffefffffffffffff` movabs at
     `0x14021092e–956`). Per record, either direction by a mode byte
     (dead write branch in this construction): u32, u32, u16, u16,
     two vec3f→double conversions via `0x140188c60` (`0x140210a3d`),
     two u16-length-prefixed strings via `0x1401889c0`
     (`0x140210aae`/`0x140210abb`), 12-byte double+f32 tail
     (`0x140210acd–af5`). The two vec3s accumulate into the entry
     AABB (`minsd`/`maxsd` at `0x140210a42–a0`).
   - Final assembly (`0x140210b60` loop): per sub-record, copies the
     record fields into a stride-0x48 sub-object in the ring at
     entry+8 (init `0x1408d0fd0` at `0x140210b3d`), then allocates
     and **unconditionally** memcpys that record's vertex buffer
     (`count*0x1c`, `0x140210c22`) and index buffer (`2*count`,
     `0x140210c43`) from the temp group arrays, finishing with
     `0x14020ff20` (`0x140210c4f`) and `0x1408f74b0` (`0x140210c5f`)
     — sub-object completion endpoints, not opened further.
   - Sharp edges: (a) wrong-magic/wrong-version files parse as
     garbage instead of failing; (b) a file truncated after the
     8-byte header "loads" with entry byte+0 = 1 and zero
     groups/records; (c) truncated vertex data leaves
     allocated-but-uninitialised group buffers that the final
     unconditional memcpys copy into the entry — same
     uninitialised-tail family as TXTR (`0x140188f40`, session 8)
     and WAV (`0x140193960`, session 7); (d) all counts are u16
     (u32 only for the index count), so per-group vertices cap at
     65535 by format, not by a loader check.
3. **Geometry slots do no file I/O (closes session-8 finding 6).**
   `mm_resource_geometry` vtable `0x140b16ac0` slots: 0=`0x1401b1800`,
   1=`0x1401afb40` (gen GL names at +0x60/+0x64 via GLEW
   `*0x140cec3d0`, stats++), 2=`0x1401afb80` (delete both names via
   `*0x140cec398`, zero qword at +0x60, stats−−/bytes−=), 3=
   `0x1401afbf0` = H's `upload_if_changed` (binds ARRAY_BUFFER
   `0x8892`/ELEMENT_ARRAY_BUFFER `0x8893`, `glBufferData` usage
   `0x88e4` or SubData on the cached-count match, temp strings
   `"vertex buffer"` `0x140b87b98` / `"index buffer"` `0x140b87b68`
   built before the silent `glGetError` drains, then **frees the CPU
   vertex buffer (+0x28/+0x30) and index buffer (+0x38/+0x40)** and
   zeroes the counts at +0x48/+0x50). The CPU copies filled by
   finding 2 therefore live only until the first slot-3 pass. The
   geometry creator `0x1401b2d10` (alloc 0x68, vptr
   `0x140b16ac0` at `0x1401b2d67`) inserts at `mgr+0x180`
   (`lea 0x180(%rbx),%rcx` at `0x1401b2d92`) — a session-8 group
   base; its 6 E8 sites include `0x1401ba790` (finding in
   Corrections), `0x14020f4cc`, `0x140261b74`, `0x140839080` ×3.
   Extension gate `0x140212050` has exactly **3 sites** binary-wide
   (sender `0x140852ca1`, receiver `0x140846871`, menu
   `0x140845483`) — the mesh loader does not gate by extension.
4. **Ring258→ring270: teardown-only mover `0x1401b2e90` (step 2
   closed with a bounded negative).** `0x1401b2e90` (2 E8 sites:
   tick state-exit branch `0x1408e0eec` on `[inner+0x9a20]+8` after
   a slot+0x20 call, state teardown `0x14089cdb7`): (a) clears the
   ring at mgr+0x240 via `0x14089da60` (`0x1401b2ea9`) — every
   pending deferred event is deleted via slot0(elem,1) **without**
   its slot+0x20 execute ever running (`0x14089da60` body:
   per-element deleting-dtor call at `0x14089da9e`, then free items
   and zero the ring); (b) if ring258 count (rsi+0x28, rsi=mgr+0x240)
   ≠ 0, pops **all** of ring258 (`0x1408d2320` on `lea 0x18(%rsi)`
   at `0x1401b2ed4`) pushing each into ring270 inline (grow
   `0x1408e2260` min-32 at `0x1401b2eec–f7`, slot store
   `0x1401b2f18`); (c) frees the items at mgr+0x108 and deletes list
   nodes directly via slot0 (walk from mgr+0xc0 at `0x1401b2f5b` —
   teardown continues past the slice read). Census evidence for the
   negative: the ring-pop helper `0x1408d2320` has exactly 18 E8/E9
   sites binary-wide; the only resource-cluster sites are
   `0x1401b18b6` (1b1880: ring240→ring258) and `0x1401b2ed4`
   (1b2e90: ring258→ring270); the rest are in unrelated rings
   (`0x1401aa310`, `0x140240640`, `0x140240a70`, `0x140266330`,
   `0x1402e7250`, `0x14059bca0`, `0x14074c470`, `0x14084c850` ×2,
   `0x14086a4c0`, `0x14086cfa0` — not individually re-verified as
   non-mgr rings). A lea-disp32 census for mgr+0x258/+0x270 returns
   many coincidental other-object offsets (spot-verified false
   positives: `0x1406745e0`/`0x140674870` use stride-0xe8 rings grown
   via `0x1408e4d00`, not the mgr pointer rings). Caveat: a producer
   pushing into ring270 through a passed-in ring pointer is not
   excluded by the pop census alone (next step 2). Working model:
   ring240 = pending (execute slot+0x20) → ring258 = executed,
   retained → teardown moves 258→270 for slot+0x28 cleanup+delete
   via `0x1401b1920`. Tick sel1/sel4 ring270 drains
   (`0x1401b19f0`/`0x1401b1f60`, session 8) therefore only do work
   after a teardown moved items, in the identified flows.

### Proposed fixes (write-ups only — nothing applied, per GOAL.md)
1. **Validate mesh magic+version and propagate parse failure in
   `0x1402106f0`.** Compare the first 4 bytes and the u16 at +4
   (currently skipped unchecked at `0x140210799–7c7`); set entry
   byte+0 only after the group/index/sub-record blocks were read
   within bounds, mirroring session-8 fix 1 for TXTR. Why: today a
   renamed/non-mesh workshop file named `*.mesh` or a truncated
   download yields a "loaded" entry with garbage/uninitialised
   vertex data instead of a clean failure (findings 1–2). Risk: low
   — shipped files carry magic `mesh` and field 7 (verified on
   `unit_cube_centred.mesh` and `rock_seabed_big_01.mesh`).
2. **Log mesh load failures at the single loader call site.**
   `0x14020fa06`'s result is ignored and the entry is pushed into
   the registry ring regardless (byte+0 remains 0). Log the path on
   the `0x14021076b` failure exit so missing workshop meshes are
   diagnosable, exactly as proposed for sender case 15 in
   session 5. Risk: none (log-only).
3. **Teardown drops pending deferred events unexecuted**
   (`0x1401b2e90` + `0x14089da60` at `0x1401b2ea9`). Any texture/
   mesh creations queued in ring240 at state exit are deleted
   without running slot+0x20, silently. Proposed (design-level):
   execute slot+0x20 for pending events before the clear, or at
   minimum log the dropped count. Risk: medium — teardown ordering
   vs GL context lifetime needs the tick owners' input (C/H).
4. Sessions 2–8 fixes stand unchanged; session-8 fix 1 (TXTR
   bounds) and this session's fix 1 are the same change pattern in
   sibling stream readers (`0x140188f40` TXTR blobs, `0x1402106f0`
   mesh groups) — worth doing together.

### Exact next step for the following session
1. **Mesh final assembly endpoints:** `0x14020ff20` and
   `0x1408f74b0` (called per sub-record at `0x140210c4f`/`0x140210c5f`)
   — likely geometry-object creation/completion per sub-record.
   Also resolve the entry+0x18 overlap noted in TYPES-K
   (AABB min.x double at +0x18 vs subring header at entry+8 set by
   `0x1408d0fd0` at `0x140210b3d`): read `0x1408d0fd0`/`0x1408d7d30`
   layouts to see which field actually owns +0x18 after load.
2. **Ring270 direct producers (close the caveat in finding 4):**
   census pushes to the mgr+0x270 ring via a passed-in base pointer
   (grow helper `0x1408e2260` sites whose rcx derives from a
   mgr+0x240/+0x270 lea), or check `0x1401b1920`'s callers'
   contexts in tick sel1 (`0x1408e0e4b`) to confirm ring270 is
   empty in normal flow.
3. **`0x1401ba790` upstream:** who fills the `data16` at
   component+0x58/+0x78 (e.g. `0x140246ce8`)? If a file read feeds
   it, that is a second mesh-adjacent loader (coordinate H's
   component lane); K needs only the disk endpoint if one exists.
4. Slot42 family (`0x1401c37b0` slots +0x150/+0x158/+0x160/+0x178):
   carried over, low priority.

### Symbols/types written this session
- `symbols/SYMBOLS-K.txt`: new entries for `0x1402106f0`
  (`load_mesh_file_into_named_entry`), `0x14020f8a0`
  (`get_or_create_named_mesh_entry_by_path`), `0x140188c60`,
  `0x1401889c0`, `0x14089da60`, `0x1401b2e90`. Deliberately no line
  for `0x1401afbf0` (H's `upload_if_changed` in SYMBOLS-H) or
  `0x14020fa80` (identity unresolved).
- `types/TYPES-K.h`: session-9 block — `k_named_mesh_entry_58`
  (loaded byte, subring base, AABB doubles with the +0x18 overlap
  caveat, name string) and the on-disk `.mesh` layout; deferred
  ring 240→258→270 flow note updated to teardown-only mover.
- Scratch: `scratch/s10_20f8a0.txt`, `s10_2106f0_full.txt`,
  `s10_cluster.txt`, `s10_ring258.txt`, `s10_extgate.txt`
  (background scan, superseded by the fast census quoted in
  findings), `s10_session9.txt` (this entry's source).

## 2026-12-09 01:04 UTC — session 10 (mesh final assembly = deferred events, entry+0x18 overlap resolved, ring270 caveat narrowed, 1ba790 upstream negative)

### What I looked at this session
- Executed session-9 next steps 1–3 (slot42 again deferred).
  Methods: objdump slices (`scratch/s11_20ff20.txt`, `s11_8f74b0.txt`,
  `s11_8f4750.txt`, `s11_20f4c0.txt`, `s11_20f600_670.txt`,
  `s11_mesh_final.txt`, `s11_8d0fd0.txt`, `s11_8d7d30.txt`,
  `s11_246c90.txt`) plus python PE/.pdata censuses
  (`s11_census.txt`: fast `bytes.find` E8/E9 rel32 census with pdata
  attribution for `0x1401ba790`/`0x1401ba990`/`0x1401b1920`/
  `0x14020ff20`/`0x1408f74b0`/`0x1408f4750`; COL/TD python reads for
  the six event/container vtables; lea-disp32=0x270 census).
  Binary sha256 unchanged (`d854d698…c86e0`). Overlap: H owns
  geometry slot 3 and the tick/draw path (executors recorded here only
  to their file-I/O-negative endpoint); E/H own the component
  data16 origin in finding 4.

### Corrections to earlier sessions
- **Session-9 finding 2's closing endpoints are not geometry-object
  creation.** `0x14020ff20`/`0x1408f74b0` queue deferred events;
  the `mm_resource_geometry` object is created later by the
  create-event execute `0x14020f4c0` → `0x1401b2d10` (finding 1).
- **Session-9 TYPES-K entry+0x18 "overlap" caveat is resolved: there
  is no overlap** (finding 2). The sub-object array header at
  entry+8 is 16 bytes {items, capacity}; the AABB doubles at
  entry+0x18…+0x40 are real fields.

### Concrete findings
1. **Mesh final assembly queues three deferred events per
   sub-record** (call order in `0x1402106f0` at `0x140210c4f`/
   `0x140210c5f`, per sub-record):
   - `0x14020ff20` (ring_owner=loader arg0 saved at `[rbp+0x17]`,
     slot=element base): get-or-create — if `*slot!=0` return;
     else `[slot+8]=ring_owner`, alloc 0x10 container (vtable
     overwritten `0x140b62cf8` `c_resource_object_base` →
     `0x140b772e8` `c_resource_object_geometry`, 2 slots
     `0x140210fc0`/`0x14020f140`, `[+8]=0`), alloc 0x10 create
     event (vtable →`0x140b68cf8`
     `event_create_object_geometry@c_resource_manager_deferred`,
     `[+8]=container`), inline pointer-ring push into ring_owner
     {items+0,cap+8,head+0xc,count+0x10} (`0x1408e2260` grow at
     `0x14020ffbb`). 55 E8 sites binary-wide (generic deferred
     geometry creation; mesh loader is one).
   - `0x1408f74b0` (same owner/slot, r8=temp stack struct built in
     the final loop: vertex buf/len at +0/+8, index buf/len at
     +0x10/+0x18, vertex count +0x20, index count +0x24): returns
     if `*slot==0`. Vertex event alloc 0x28 (vtable →`0x140b6abe8`
     `event_update_object_geometry_vertex`, `[+8]=container`,
     `[+0x20]=vertex count`, `[+0x24]=0x1c` stride), **steals**
     temp vertex buf/len into event +0x10/+0x18 by swap-with-zero,
     registers via generic ring push `0x1408f4750` (1225 E8 sites;
     {items,cap,head,count} grow max(32,2·cap)). Index event
     identically (vtable →`0x140b6e558`, `[+0x20]=index count`)
     **except `[+0x24]` is never written** — the 0x28 alloc goes
     through plain malloc wrapper `0x14095ca68` (no zeroing), so
     every index event carries a garbage dword at +0x24. Its
     execute never reads it (below), so it is dead today.
     17 E8 sites for `0x1408f74b0`.
   - Executors (vtable slot 1 each): create `0x14020f4c0` calls
     `0x1401b2d10(mgr)` and stores the geometry into
     `[[event+8]+8]`; vertex `0x14020f600` takes
     `geometry=[[event+8]+8]` (null → silent return at
     `0x14020f618`), calls `0x1408bce20(mgr+0x1c8, geometry)`,
     swaps event buf/len with geometry vertex buf/len
     (+0x28/+0x30), sets geometry+0x4c=vertex count and
     geometry+0x48=stride 0x1c — exactly the CPU buffers slot 3
     later uploads and frees (session 9); index `0x14020f670`
     mirrors it (geometry +0x38/+0x40, +0x50=index count; null →
     silent return at `0x14020f688`). No file I/O in any execute.
     Because the final loop frees its temp buffers only when
     len≠0 (`0x140210c65`/`0x140210c86`), the steal (len zeroed)
     is a clean move — no double free, no copy of vertex/index
     data in final assembly.
2. **Entry+0x18 overlap resolved.**
   `0x1408d0fd0(arr, edx=new_count)` is a sized-array resize for
   stride-0x48 elements: early-out if capacity+8 already equals
   the count, frees old items, allocs `count*0x48` and zeroes
   8 qwords per element; it writes **only** items+0 and
   capacity+8. The mesh loader calls it on `entry+8` with the
   sub-record count (`0x140210b3d`); elements are then indexed
   directly (stride-0x48 walk), never through head/count. So the
   header is {items+0x08, capacity+0x10 u32, pad+0x14} and the
   AABB doubles init'd at `0x140210938–956` (+0x18 min / +0x30 max,
   ±DBL_MAX) occupy real, non-overlapping fields. Zero-sub-record
   path: `cmp %bx,%ax` at `0x14021095c` (ax=0) `jae 0x140210cba`
   resizes the array to r15d=count and falls into temp cleanup —
   an empty mesh still keeps the inverted ±DBL_MAX AABB and
   entry byte+0=1. The temp-record resize `0x1408d7d30` (stride
   0x80, `shl $7`) init's two k_string16s at +0x10/+0x20 and
   zeroes +0x30…+0x68 per element; cleared to 0 at `0x140210ccd`.
3. **Ring270 producers: caveat narrowed, still open.**
   Re-census: `0x1401b1920` has exactly 2 E8 sites (`0x1401b19f0`,
   `0x1401b1f60` — the drainers). No `lea disp32=0x270` exists in
   the `0x1401b1800–0x1401b3000` resource cluster (grep of
   `s10_cluster.txt`); a binary-wide lea+0x270 census finds 196
   sites, all on other objects' fields. A producer outside the
   cluster would have to pass `mgr+0x270` (or a ring pointer
   derived from it) explicitly — not excluded by these censuses,
   but no normal-flow producer was found. Working model from
   session 9 stands: ring258→270 only via teardown `0x1401b2e90`.
4. **`0x1401ba790` upstream: no disk loader (bounded negative).**
   Fresh census: 61 E8 + 5 E9 sites in 40 pdata caller functions
   (supersedes session 9's 43+6 count), dominated by the
   `0x1401dxxxx` component builders (top `0x1401dc220` ×6,
   `0x1401d9d50` ×5). Representative caller `0x140246c90`:
   builds a transform struct at component+0x80 (floats from
   +0x70/+0x74/+0x10/+0x14, int +0x78→+4, name-holder ptr from
   `[ctx+0x128]`→+0x20), passes `r8=&component+0x58` (pre-filled
   data16), `rdx=[ctx+8]`; a second call is gated on byte
   component+0x7c≠0 with the same buffer. Its only calls are
   `0x1401ba790`×2, `0x1401bb820`, `0x1401bba60`, GLEW-indirect,
   free — **no file helpers**. Combined with session 9's census
   (no caller function contains a file helper), the data16 at
   component+0x58 originates in-memory upstream (component
   construction/XML parse — E/H lane), not in a second
   `.mesh`-style file reader.

### Proposed fixes (write-ups only — nothing applied, per GOAL.md)
1. **Initialise the index-event +0x24 field** in `0x1408f74b0`
   (second alloc, after `0x1408f7546`): store 0 (or the index
   element size 2) at `[event+0x24]`, mirroring the vertex
   event's `0x1c` store at `0x1408f7514`. Why: today every mesh
   index event carries uninitialised malloc bytes in an object
   field; harmless only because `0x14020f670` never reads it —
   any future generic event copy/log/destruct path that touches
   +0x24 reads garbage. Risk: none (field currently dead).
2. **Empty meshes keep an inverted AABB and loaded=1**
   (`0x140210778` sets byte+0 before parse; `0x14021095f` jae to
   `0x140210cba` skips all records after the ±DBL_MAX init):
   zero the AABB (or clear byte+0) on the zero-sub-record path.
   Pairs with session-9 fix 1 (validate magic/version, set
   loaded only after a bounded parse). Risk: low — a zero-record
   mesh has no geometry to bound.
3. **Log null-geometry skips in the vertex/index executes**
   (`0x14020f618`/`0x14020f688`): the events own stolen vertex/
   index buffers; if ordering in the owner ring ever changes
   (or the create event is dropped), the execute silently
   returns and the processor deletes the event with its buffers
   — geometry silently missing its buffers with no diagnostic.
   A one-line log at the null branch makes this diagnosable.
   Risk: none (log-only).
4. Sessions 2–9 fixes stand unchanged.

### Exact next step for the following session
1. **Owner-ring processor for mesh events:** the events are
   pushed into loader arg0's ring at +0x00 (registry ring of the
   same object sits at +0x18, per `0x14020f8a0` dedup walk) and
   execute via vtable slot +8 — find that ring's processor and
   the mgr object's identity (definition-builder lane; H owns
   geometry/tick). K endpoint only: confirm no file I/O and
   whether processing is budgeted like `0x1401b19f0`.
2. **Component+0x58 data16 origin** (only if a file read appears):
   trace one `0x1401dxxxx` builder's caller chain to where the
   buffer is filled (coordinate E/H; K needs only a disk
   endpoint if one exists).
3. Slot42 family (`0x1401c37b0` slots +0x150/+0x158/+0x160/+0x178):
   carried over, low priority.
4. `0x1408bce20(mgr+0x1c8, geometry)` (called by both update
   executes): identify only if it touches files/stats K owns.

### Symbols/types written this session
- `symbols/SYMBOLS-K.txt`: new entries for `0x14020ff20`,
  `0x1408f74b0`, `0x1408f4750`, `0x14020f4c0`, `0x14020f600`,
  `0x14020f670`, `0x1408d0fd0`, `0x1408d7d30`, and data labels
  `0x140b772e8`, `0x140b68cf8`, `0x140b6abe8`, `0x140b6e558`.
- `types/TYPES-K.h`: session-10 block —
  `k_named_mesh_entry_58_v2` (16-byte array header at +8, AABB at
  +0x18 real) and `k_mesh_geometry_event_container` + event
  field notes (vertex +0x24 stride; index +0x24 garbage/dead).
- Scratch: `scratch/s11_*.txt`, `scratch/s11_census.txt`.

## 2026-12-09 01:08 UTC — session 11 (8bce20 sorted-ring insert, container slot1 = geometry ref release, deferred consumer cluster-negative)

### What I looked at this session
- Session 10 landed in parallel in this directory (canonical + worker-K
  copies synced at 01:05, both 2790 lines); verified its load-bearing
  claims against the `s11_*` slices (20ff20/8f74b0 executes, 8d0fd0/
  8d7d30 resize shapes) — all corroborated. Executed session-10 next
  steps 4 (8bce20 identity) and 1 bounded (owner-ring processor hunt);
  step 2 left to E/H, step 3 slot42 deferred again.
- Methods: objdump slices (`scratch/s12_8bce20.txt`, `s12_20f080_200.txt`,
  `s12_defbuilder_rcx.txt`, `s12_20f8a0_call.txt`, 0x1408d7ef0 head,
  deferred_destroy_flag xref window at 0x14051bc80) plus python
  censuses (`s12_cluster_fns.txt`: pdata map for `0x14020f000–0x140211200`
  + `call [reg+8]` byte-pattern scan; `s12_8bce20_calls.txt`: pdata size +
  internal-call census + RIP-lead census for the string at
  `0x140b906f8`; `s12_deferred_class.txt`: TD/COL scan).
  Binary sha256 unchanged (`d854d698…c86e0`). Overlap: H owns the
  geometry-group lifecycle (this session records only the K-side
  endpoints); J has the same deferred-consumer hunt as its own next
  step 2 (PROGRESS-J) — coordinated, not duplicated beyond the
  cluster-negative below.

### Corrections/refinements to earlier sessions
- **Session-10 finding 4's representative caller `0x140246c90` is a UI
  label build slot, not a mesh/component builder.** Worker C identified
  the class behind ctor `0x140246ab0` as a UI label whose vtable slot
  +0x08 is `0x140246c90` ("sets string/floats at +0x80", PROGRESS-C) —
  exactly the `component+0x80` struct built in the slice. So
  `0x1401ba790`'s callers are UI/component in-memory builders feeding
  a pre-filled data16; session-10's no-disk-loader conclusion stands
  and is strengthened (the +0x58 buffer is label/widget state, E/C/H
  lane).
- **Container vtable slot 1 (`0x14020f140`) is a release/unregister
  operation, not an execute** (session-10 symbols listed it as slot 1
  without a role). The mesh executes are the *event* slot 1s
  (`0x14020f4c0`/`0x14020f600`/`0x14020f670`); container slot 1 is
  finding 2 below.

### Concrete findings
1. **`0x1408bce20` identified: sorted-pointer-ring insert-unique
   (355 B, no file I/O) — session-10 next step 4 closed negatively
   for K.** Binary-searches the ring `{items+0, cap+8, head+0xc,
   count+0x10}` by raw pointer value (div-mod index at `0x1408bce6b`,
   compare at `0x1408bce6d`), early-outs if the pointer is already
   present (`je 0x1408bcf68`), otherwise insert-sorted shift in the
   tail. Its **only** internal call in the whole body is the ring
   grow `0x1408e2260` at `0x1408bceac` (python census). The geometry
   vertex/index executes call it as `(mgr+0x1c8, geometry)` — the
   sorted ring of the geometry manager group at mgr+0x180 (stride-
   0x60 group per session 8: pending +0x180, done +0x198, unload
   +0x1b0, ring +0x1c8), i.e. a "geometry objects with CPU buffers
   pending upload" registry keyed by pointer for the release path
   in finding 2.
2. **Container slot 1 = geometry ref release via `0x1408d7ef0`.**
   `c_resource_object_geometry::release_geometry_ref` `0x14020f140`
   (container vtable `0x140b772e8` slot 1): if `[container+8]` is
   non-null, calls `0x1408d7ef0(mgr+0x180, geometry)` at
   `0x14020f15c` and zeroes `[container+8]`. `0x1408d7ef0(rcx=group,
   rdx=node)` decrements the node refcount `[node+8]` (`0x1408d7ef7`)
   and returns while non-zero; at zero it removes the node pointer
   from the group's sorted ring at group+0x48 (binary search + shift
   from `0x1408d7f50`), then by owner field `[node+0x20]` either
   move-appends done→unload (group+0x18 list → group+0x30 list via
   `0x1401ad130`, `0x1408d8073–82`) or pending→delete
   (unlink + slot0 deleting dtor via `0x1401ad1a0`, `0x1408d808c–92`).
   Sibling twins `0x14020f0b0`/`0x14020f0e0`/`0x14020f110`/
   `0x14020f170` are the same shape for other container types,
   passing group bases mgr+0x0 / a +0x20 field / mgr+0x120 /
   mgr+0xc0 respectively (not dissected further; H lane).
3. **Deferred-consumer hunt: bounded negative inside the cluster.**
   A pdata census of `0x14020f000–0x140211200` (the deferred-event
   cluster: containers, executes, enqueues, mesh getter/loader)
   finds exactly **one** `call [reg+8]` (FF /2 disp8=8) site in the
   whole range: `0x14020f1c0` in `0x14020f1d0` — itself an
   event-execute shape (calls container slot 1 on `[event+8]`, then
   tail-jmps the container's deleting dtor slot0(event+8,1) at
   `0x14020f1e9`), not a ring drain. No `call [rax+8]` ring
   processor exists in the cluster. There is also **no standalone
   RTTI TypeDescriptor** for `c_resource_manager_deferred` (python
   string scan: only the 14 nested `event_*` TD names, e.g.
   `event_create_object_geometry` TD VA `0x140ce0d40`), so the
   manager class cannot be walked from its TD. The owner ring
   (at owner+0x00; registry ring at +0x18 per `0x14020f8a0`) is
   threaded from app-init through `0x14046ea00`/`0x14046fb20`
   (J's chain); the mesh builder passes it as arg3 (`mov %r8,%r14`
   at `0x1406b2107` in `0x1406b20c0`, `rcx=%r14` at every
   `0x14020f8a0` site). Consumer remains open (shared with J
   next-step 2); the executes it would dispatch are already proven
   file-I/O-free (session 10), so residual K risk here is nil.
4. **`"deferred_destroy_flag"` (`0x140b906f8`) is an XML field name,
   not a global toggle.** Sole RIP-lea xref at `0x14051bcc3` passes
   it as r8 (with the value byte in `bpl` on the stack) to the XML
   bool writer `0x140192ce0` at `0x14051bcd2`, gated by the
   surrounding doc-field checks. No K-relevant file path.

### Proposed fixes (write-ups only — nothing applied, per GOAL.md)
- No new fix. Note (load-time only): the geometry executes insert
  into the mgr+0x1c8 sorted ring per sub-record (`0x1408bce20`
  insert-shift is O(n) pointer moves), so mesh-heavy definition
  builds pay O(n²) worst-case pointer moves in that ring. The ring
  must stay sorted for `0x1408d7ef0`'s binary-search removal, so an
  append+lazy-sort would need a dirty flag on the release path —
  H-lane design call, flagged here only with the evidence above.
- Session-10 fixes 1–3 and sessions 2–9 fixes stand unchanged.

### Exact next step for the following session
1. **Deferred consumer (coordinate J):** trace the owner ring from
   the app-init factory (`0x14046ea00`/`0x14046fb20` args) to its
   holder field, then census that holder's tick-side readers for a
   `call [rax+8]` drain — or a binary-wide `call [reg+8]` census
   filtered to functions also containing a ring-pop/div pattern.
   K endpoint only: confirm budgeted or not.
2. **Sorted-ring readers at mgr+0x1c8:** who besides `0x1408d7ef0`
   (removal) and the two executes (insert) touches the geometry
   sorted ring — determines whether the O(n) insert note above
   matters (H lane).
3. Slot42 family (`0x1401c37b0` slots +0x150/+0x158/+0x160/+0x178):
   carried over, low priority.

### Symbols/types written this session
- `symbols/SYMBOLS-K.txt`: new entries for `0x1408bce20`,
  `0x1408d7ef0`, `0x14020f140`, `0x14020f1c0`.
- `types/TYPES-K.h`: session-11 note — geometry group at mgr+0x180
  (pending/done/unload lists + sorted ring at +0x1c8) and the
  container-release flow.
- Scratch: `scratch/s12_*.txt` (cluster census, 8bce20 calls,
  deferred-class scan, slices).

## 2026-12-09 01:13 UTC — session 12 (VFS binary writer + generated-buffer writer family, fopen census closed, named-blob wrapper, deferred consumer FOUND app-side)

### What I looked at this session
- Executed session-11 next steps 1–2 (slot42 again deferred).
  Methods: python PE/.pdata censuses (`scratch/s13_scan.py` →
  `s13_scan_out.txt`: E8/E9 censuses for both CRT fopen wrappers,
  sorted-ring helpers, mesh builder, VFS read, ring pop; lea-disp32
  censuses for 0xbb670/0x1c8/0x180/0x270; `call [reg+8]` candidates
  by function; `s13_census2_out.txt`: callers of the new writers and
  of `0x140298a70`; `s13_lea_owner_out.txt`: lea censuses for the two
  owner-object fields) + objdump slices (`s13_01401838e0.txt`,
  `s13_183cf0.txt`, `s13_01401f1ce0/3300/3570.txt`, `s13_1f3250.txt`,
  `s13_1f3d50_3e90.txt`, `s13_298a70.txt`, `s13_564a10.txt`,
  `s13_194070.txt`, builder call sites, `s13_014084df42.txt`,
  `s13_84e10d_tail.txt`, `s13_014083e2a0.txt`, `s13_0140898450.txt`,
  `s13_014089a5c0.txt`, `s13_83e420.txt`). pefile import read for
  IAT `0x140a97158`. Binary sha256 unchanged (`d854d698…c86e0`).
  Overlap: J owns the definition-builder side of the owner chain
  (this session adds the consumer + menu registrations); H owns
  geometry/tick; G owns addon-script sites of `0x140183cf0`.

### Corrections to earlier sessions
- **Session-11 step-2 framing refined:** sorted insert `0x1408bce20`
  (49 sites / 33 funcs) and sorted remove `0x1408d7ef0` (139 sites /
  40 funcs) are *generic* ring helpers used binary-wide, not
  geometry-specific. The geometry ring's readers are bounded in
  finding 6.
- **Sessions 9–11 "deferred owner identity unresolved" is now
  resolved to two concrete instances** (finding 5): the app object
  subobject at `app+0xce5a0` and the menu-state subobject at
  `state+0xbdcf8`.
- **Session-12 first read of tile parser `0x140194070` corrected:**
  its short-stream count fallback (`movzwl 0xa0(%rsp)` at
  `0x140194148`) reads the entry `r8d` arg saved at entry+0x18 —
  *not* an unwritten stack slot (contrast TXTR `0x1408f43e0`,
  session 8, which stands).
- **Fopen census now closed for game code** (finding 3): no other
  synchronous readers exist via either CRT fopen wrapper.

### Concrete findings
1. **VFS binary writer `0x1401838e0` (736 B; 7 E8 sites) — the
   write twin of session-2's `0x140183600`, previously unrecorded.**
   `(mgr rcx→rbx, uint8 type dl→r15, k_string16 *path r8→rdi,
   k_data16 *data r9→r12)`. Mount-wait gate (lock/stack guard at
   `0x140183918–954`, same mgr+0x50/+0x98/+0x9c protocol), then a
   type compare chain (`0x140183960–981`): types {2,3} → body A at
   `0x140183a21`; types {0,1} → body B at `0x140183ac6` (byte-identical
   duplicated bodies, same pattern as `0x140183600`): resolve via
   `0x140182dd0` (`0x140183a3e`/`0x140183ae3`), `fopen` via wrapper
   `0x1409afcac` with mode `"wb"` (literal `0x140ae7948`, bytes
   verified) at `0x140183a51`/`0x140183af6`, single
   `fwrite(data,1,len,FILE*)` at `0x140183a6f`/`0x140183b14` —
   **return ignored** — `fclose`, `sil=0` on open-success / 1 on
   open-fail. **Type 4**: lock, `gen++` ([mgr+0x98]++) + broadcast
   (`0x14095ebc4` at `0x1401839dc–a00`), destroy input path, return
   **al=0 with no I/O** (`0x140183a1a`). **Type ≥5 (incl. type 5)**:
   same broadcast+destroy, return **al=1, no I/O** (`0x1401839d5`) —
   so this writer does *not* support the mount-probe type 5 at all;
   mount writes go through user-folder writers instead. Zero-len
   data still creates the file (fopen+fwrite(…,0)). No parent-dir
   creation: resolving type 0/1 into a missing `system/`/`rom/`
   subdir fails open (sil=1). Callers (7): copy-out wrapper
   `0x140183cf0` at `0x140183dad`, neighbour `0x1401f3250` at
   `0x1401f32cb`, tile blobs `0x140564820` at `0x140564983` and
   `0x140564e40` at `0x140564f16`, definition builder `0x1406e66e0`
   at `0x1406e8124`, app init `0x1407c4720` at `0x1407c5b64`, menu
   `0x140824490` at `0x140825ee9`. Copy-out wrapper `0x140183cf0`
   (528 B; 4 sites / 3 funcs: `0x1401909a0`, addon `0x1405d5e10` ×2,
   menu `0x14082ad20`): copies data+name to temps, calls
   `0x1401838e0`, `sete` inverts to **1 = success**, frees temps,
   destroys caller name (same family as `0x140183bc0`, session 2).
2. **Generated-buffer writer family (all text-mode, all single
   unchecked `fwrite`).** Generator `0x1401f3d50(desc rcx→r14,
   out rdx→r15)`: reads `u32 [desc+0]`, `u16 w [desc+0x18]`,
   `u16 h [desc+0x1a]` (`0x1401f3d81–8b`), inits a stream via
   `0x140193090` (`0x1401f3d91`), nested-loops `y<h, x<w` calling
   `0x140193150(desc,x,y,&0xffff-sentinel)` (`0x1401f3ddb`) and
   `0x1401932c0` (`0x1401f3df9`), materialises an owned buffer via
   `0x140182380` (`0x1401f3e30`) into `out` (buf+0/len+8). Identity
   of the picture (procedural u16-grid) is not claimed; helpers not
   opened. Three destinations, all mount-gated + gen++ broadcast:
   - `0x1401f3250` (431 B; sole caller `0x140801b36` in mega-fn
     `0x1407fdf70` at +0x3bc6): generate, copy name, call VFS binary
     writer `0x1401838e0` with **dl=3** at `0x1401f32cb` — return
     **ignored** (no test), free buffer, void return.
   - `0x1401f3300` (611 B; 3 callers: workshop `0x140602cb0` at
     `0x140603065`, `0x1407bcb40`, `0x1407dda90`): generate to
     `[rsp+0x20]` data16, convert rel name narrow→wide
     (`0x14017b5c0`), user base `0x1401f43e0` (`0x1401f33bb`),
     concat `0x1408f6d10` (`0x1401f33cb`), SSO-aware narrow copy,
     `ensure_parent 0x1401f3f50`, `fopen_s "w"` (`0x1409afc4c` at
     `0x1401f349d`), `fwrite` at `0x1401f34c2` unchecked, **void
     return** (no status at all).
   - `0x1401f3570` (556 B; 5 sites/4 funcs incl. app init
     `0x1407c4720`, `0x1407fdf70`, menu loaders `0x140824490`/
     `0x140840b50`): generate, convert name→wide, temp base
     `0x1401f3e90` (`0x1401f362b`), concat `0x14093b400`
     (`0x1401f363b`), move result into caller out-wstring (arg4,
     move-assign at `0x1401f3658–374` with empty-string constant
     `0x140bb5810`), ensure parent, `fopen_s "w"`, `fwrite` at
     `0x1401f36ff` unchecked, **`sil=1` set on open-success alone**
     (`0x1401f370d`), return al=sil.
   - Base getter `0x1401f3e90` (out rcx) = **`GetTempPathW`**
     (IAT `0x140a97158`, pefile-verified): 0x104-wide stack buffer,
     `(ret−1) > 0x103` at `0x1401f3ee1` → empty string (literal
     `0x140ae18ec`); else assign buffer. 9 sites/5 funcs.
   - Sibling `0x1401f1ce0` (692 B; 4 callers: dual-path loader
     sibling `0x14020c120` at `0x14020c22f`, `0x1403906a0`, vehicle
     fn `0x1404c3f70` at `0x1404c3fd8`, menu `0x140840b50`):
     `(out_wstring rcx→r14, mgr rdx→rbx, rel r8→r12, data r9→r15)`;
     temp base + wide literal **`"StormworksWorkshopVehicle/"`**
     (`0x140b92fd8`, len 0x1a via `0x1408dcb70` at `0x1401f1da9`),
     concat with converted rel (`0x14093b400` at `0x1401f1e04`),
     then the *same* wide path is converted wide→narrow **three
     times** (`0x1408dcc90` at `0x1401f1e5b`, `0x1401f1e91`,
     `0x1401f1ec1`; the third result is assigned to a temp and
     freed unused), ensure-parent, `fopen_s "w"` on the wstring
     c_str (SSO cap check `[r14+0x18] < 8` at `0x1401f1eed`),
     `fwrite` at `0x1401f1f1e` unchecked, returns out-path ptr
     (`mov %r14,%rax` at `0x1401f1f61`).
3. **CRT fopen census closed.** Wrapper `0x1409afc4c` (fopen_s,
   session 2): exactly **8 sites / 7 funcs**, all in the
   `0x1401fxxxx` cluster (`0x1401f0220`, `0x1401f1320`,
   `0x1401f1900`, `0x1401f1ce0`, `0x1401f1fa0` ×2, `0x1401f3300`,
   `0x1401f3570`). Wrapper `0x1409afcac` (fopen returning FILE*):
   exactly **13 sites / 11 funcs** — VFS family (`0x140182d10`,
   `0x140182dd0` probe, `0x140183350` ×2, `0x1401838e0` ×2), addon
   `0x1405fcb80` (G lane), workshop `0x140601a10`, WinMain
   `0x14089bf90` at `0x14089c063` (mode `"w"` literal `0x140ae2cc4`
   — the log.txt logger open), and 4 small wrappers in the
   `0x14009xxxx–0x1400axxxx` CRT region (`0x14009a7b2`,
   `0x1400a67b0`, `0x1400a6933`, `0x1400ac650`) not dissected
   (address-region identification only). Conclusion: every game
   synchronous file read/write goes through the inventoried
   helpers; there is no other hidden loader behind these wrappers.
4. **Named-blob wrapper `0x140298a70` (211 B; 327 E8 sites / 6
   funcs) dissected** — the mass registration path behind the
   definition builders. `(out_holder rcx→rsi, target rdx→rbp,
   mgr r8→rbx, name stack5→rdi)`: `*rcx=0` at entry (`0x140298a8c`),
   name temp-copied (alloc len+1 + memcpy incl. NUL at
   `0x140298aba–ad0` — because `0x140183600` destroys input), read
   **`0x140183600(mgr, dl=5, &temp, &outbuf)`** at `0x140298ae5`
   (type-5 mount probe per asset — full session-2 probe cost ×327
   per definition build), on `al==0` parse via `0x140298b50`
   (3417 B; `0x140298af9`, also calls `0x14020ff20` at +0xf9 —
   parser is E/H lane, not opened), destroy name, free outbuf if
   len≠0. Caller funcs: mesh builder `0x1406b20c0` (~300 sites —
   i.e. most definition fields are named blobs, not just meshes),
   `0x14058ebc0` ×11, `0x1404e9710` ×2, `0x1404d5f80`, `0x1404d7340`,
   app-init `0x1405e7b20` at `0x1405e7f99`. Siblings:
   `0x140564a10` (387 B; callers tile thread `0x140575c50` at
   `0x1405763e0`, `0x1406469e0` at `0x140646a35`): builds a 0x18
   wrapper over a stack descriptor {buf/len/cap, +1/threshold 0},
   copy name, `0x140183600(mgr=ctx+8, dl=5, …)` at `0x140564ae6`,
   on success `0x1401f7050(&desc,&out)` (`0x140564af7`) then
   `0x140919a10(&desc, 0, cond)` (`0x140564b11`), cleanup frees —
   a tile named-resource loader; and `0x140194070` (661 B; sole
   callers physics builders `0x1402a9040`/`0x1402a9990`): dl=5
   read at `0x1401940ea`, remaining-guarded stream parse — u16
   counts (fallback = saved `r8d` arg, see Corrections), resize
   `0x1408da630`, per-element (stride 0x20) u16 + `0x1408da750`
   allocs, 12-byte records (double+u32 copied only if
   remaining≥0xc at `0x1401941b7`), second u16 count + aligned
   alloc `count*4` (`0x140194225`) + u32 copies; `al=0` success /
   1 read-fail (`0x1401942b6`/`0x1401942eb`).
5. **Deferred-ring consumer FOUND (app side); menu side narrowed.**
   Owner instances: (a) **app object +0xce5a0** — factory
   `0x14084b0d0` passes `lea 0xce5a0(%r14),%r8` at `0x14084bd6f`
   as mesh-builder arg3 (holder rcx = `rsi+0x28`, arg2 =
   `[rsp+0x70]`); (b) **menu state +0xbdcf8** — menu init
   `0x14083a7b0` passes `lea 0xbdcf8(%r13),%r8` at `0x14083dab2`
   (holder rcx = `r13+0xbdd28` = owner+0x30, arg2 = `rsi+8`).
   Owner layout: pointer ring at +0x00 {items,cap,head,count},
   registry ring at +0x18 (mesh dedup walk, session 9), and at
   +0x30 the app instance has a *sibling* ring (flush ring C at
   `app+0xce5d0`); the menu holder pointer coincides with
   owner+0x30 — aliasing vs separate field unresolved, recorded
   honestly. Menu ctor `0x140898450` zeroes ring0
   (`0x1408985d1–e3`) and registry ring (stores at +0x18/+0x20/
   +0x28) and inits holder via `0x140739ed0` (`0x1408985ed`).
   Consumer: flush routine entry **`0x14084df30`** (4 E8 sites:
   `0x14084cbe0` in restart fn `0x14084c850`, `0x14084d70a` in
   `0x14084d380`, `0x14084e300` in state fn `0x14084e2b0`,
   `0x14084e4f1` in `0x14084e466`) and twin entry `0x14084e0f0`
   (0 E8; 3 E9 tail sites `0x14084d721`, `0x14084e429`,
   `0x14084e5e8`). The pdata fragments `0x14084df42`/`0x14084e0b0`/
   `0x14084e0f0`/`0x14084e10d`/`0x14084e250` are one logical
   routine (~0x14084df30–0x14084e2a4): `0x14017cd90(app+0xce1a0)`
   (`0x14084df53`), `[app+0x331]=0` (`0x14084df5f`),
   `0x1407b1e50([app+0xce190])` (`0x14084df66`); then per-ring
   **full-drain** loops — gated rings at `[[app+0xce190]+0x5b8]`
   and `+0x5c0` (session ptr = field+0xe80; gates: byte
   `[sess+0x3b48]==0` or `[sess+0x3b4c]!=-1`, and start ≤
   `[sess+0x3b50]`, at `0x14084df74–90`), unconditional rings at
   `app+0xce5d0` and `app+0xce5a0` (owner ring D): each loop
   `idx=(head+i)%cap` via `divl [ring+8]`, execute
   `call [event_vtable+8]` with `(event, &app+8)`
   (e.g. `0x14084dfcb`, `0x14084e26b`), then clear-delete via
   `0x14089da60` and reset gated ptr fields via `0x14089e2d0`.
   Ends `[app+0x331]=1` (`0x14084e284`) + tail-jmp
   `0x14017ccc0(app+0xce1a0)`. **No budget/yield anywhere.**
   Caller gate (`0x14084e2b0` at `0x14084e2eb–300`):
   `[app+0x350]==[app+0xce190]` && `[app+0x331]!=0` → flush;
   else slot+0x20 call on the previous state object. Menu side:
   state init `0x14083e2a0` registers `&owner` into `0x140546180`
   (rcx=state+0xb8118, r8=state+0x33e0), `0x140593cd0`
   (rcx=state+0xb8560), `0x1406bccd0` (rcx=state+0xbdd28) at
   `0x14083e33e/351/390`; fn `0x14083e420` passes `&owner` to
   `0x1405f6910` (r8 at `0x14083ea8d`/call `0x14083eaa5`) and
   `0x1402cd360` (rdx at `0x14083f176`) but contains **no slot+8
   drain** (grep of full slice). Menu dtor `0x14089a5c0` clears
   registry ring (`0x1408d4aa0` on owner+0x18 at `0x14089a5ec`)
   then `0x14089da60` clear-deletes ring0 **unexecuted**
   (`0x14089a5fa`) + frees items. Menu consumer remains open
   (one of the five registrants); app-side closing is solid.
6. **Geometry sorted ring (mgr+0x1c8) readers closed (bounded).**
   Generic helpers are used everywhere (finding in Corrections),
   but for the geometry group specifically: insert sites are only
   the two executes (`lea +0x1c8` ×1 each in `0x14020f61a`/
   `0x14020f68a`, within the 128-hit/70-func lea+0x1c8 census —
   all other hits are other objects: tile `0x140566xxx` cluster,
   builders, audio `0x1401a2a40`); removal is only container
   slot1 `0x14020f140` via group+0x48 (= mgr+0x1c8). No other
   resource-cluster (`0x1401bxxxx`/`0x14020fxxx`) reader exists
   in the census. Caveat: a reader taking the ring by passed-in
   pointer is not excluded by lea censuses alone.

### Reconciliation addendum (same-day parallel attempt, verified)
- A parallel interrupted K cycle (server-restart predecessor) had
  appended SESSION-12 symbol/type lines (SYMBOLS-K lines 163–177,
  TYPES-K line 512 block) before this session's were written, with
  no PROGRESS entry. Its load-bearing extras were re-verified this
  session and are adopted: **`0x1401f3d50` is an image encoder,
  not a procedural generator** — source object fields u32+0 /
  u16 w+0x18 / u16 h+0x1a, per-pixel loop via `0x140193150`
  (pixel-get, 4-byte px at rsp+0x70 sentinel-initialised
  `0x1401f3dc0`) writing via `0x1401932c0`, finalised by compressor
  **`0x140182380`** (head verified: 0x4df78 scratch alloc at
  `0x1401823ba`, doubling-grow at `0x14018247f`, core call
  `0x1401821b0` at `0x1401824c7`; blob format identity OPEN —
  PNG/zlib unproven). The `0x1401f3300` caller at `0x140603065`
  (in `0x140602cb0`) memcpys **`"thumbnails/Default_Thumbnail.png"`**
  (literal `0x140ba5ac0`, python-read) into the name temp at
  `0x14060304b` — so at that caller the encoded blob is a PNG
  thumbnail written under the user folder. Helper **`0x1401f1c30`**
  (build temp prefix: `0x1401f3e90` + append literal 26 at
  `0x1401f1c70`) verified by slice. Owner structs are **0x30
  each** (TYPES-K line 512): `app+0xce5a0` and `app+0xce5d0` are
  two sibling owners — resolving finding 5's "+0x30 aliasing"
  (menu holder `state+0xbdd28` is simply the field after the
  0x30-byte menu owner). One parallel-attempt error corrected:
  `0x1401f3570` does **not** append `"StormworksWorkshopVehicle/"`
  (no literal append in its slice; temp base + rel direct at
  `0x1401f362b`/`0x1401f363b`) — that prefix is built by
  `0x1401f1c30`/`0x1401f1ce0` only. Class attribution
  `c_application_state_game` for `0x14084df30`/`0x14084e0f0` and
  the thread stop/start reading of `0x14017cd90`/`0x14017ccc0`
  are the parallel attempt's, **not re-verified here** (no vtable
  qword for df30/e0f0/e2b0 exists in the image — python scan
  this session); final SYMBOLS-K lines below carry them flagged
  as such. Next-step 2 below is therefore partially answered
  (thumbnail/compressor), remainder open.

### Proposed fixes (write-ups only — nothing applied, per GOAL.md)
1. **Check `fwrite` in all four new writers** (`0x1401838e0` at
   `0x140183a6f`/`0x140183b14`, `0x1401f1ce0` at `0x1401f1f1e`,
   `0x1401f3300` at `0x1401f34c2`, `0x1401f3570` at `0x1401f36ff`)
   and propagate failure: `0x1401f3570` sets success on open
   alone (`0x1401f370d`); `0x1401f3250` ignores `0x1401838e0`'s
   return entirely; `0x1401f3300` returns void. Why: a short
   write (disk full, AV lock) currently leaves a truncated
   workshop vehicle / generated blob reported as success.
   Risk: low (callers already handle the bool where one exists).
2. **Budget the app deferred flush** (`0x14084df30` family):
   full-drain div-per-event over 4 rings at state transitions
   stalls the transition for the whole queue. Reuse the
   `0x1401b19f0` one-step/10 ms pattern. Constraint: the flush
   must complete (or be explicitly dropped-and-logged) before
   the menu dtor path (`0x14089a5c0`) clear-deletes ring0 —
   budget without that ordering loses events silently.
   C/H lane to apply.
3. **Menu dtor: execute-or-log before clear** (`0x14089a5c0` at
   `0x14089a5fa`): pending owner events are deleted unexecuted
   by `0x14089da60`. Extends session-9 fix 3 from the resource
   mgr ring to the definition owner ring. Risk: medium
   (teardown ordering vs the still-open menu consumer).
4. **Convert once in `0x1401f1ce0`**: the same out-path wstring
   is wide→narrow converted 3× (`0x1401f1e5b`/`0x1401f1e91`/
   `0x1401f1ec1`), the third
   result assigned to a temp and freed unused. One conversion
   suffices for ensure-parent + fopen. Risk: none.
5. Sessions 2–11 fixes stand unchanged.

### Exact next step for the following session
1. **Menu deferred consumer:** which of `0x140546180`,
   `0x140593cd0`, `0x1406bccd0`, `0x1405f6910`, `0x1402cd360`
   stores `&state+0xbdcf8` and drains slot+8? (coordinate J/H;
   K endpoint: budgeted or not, and dtor-drop ordering.)
2. **Generated-buffer identity:** descriptor producers at the
   `0x1401f3300`/`0x1401f3570`/`0x1401f3250` callers (workshop
   `0x140602cb0`, `0x1407fdf70`, app-init `0x1407c4720`) +
   helpers `0x140193090`/`0x140193150`/`0x1401932c0` — what
   image is generated and why three destinations (VFS type 3 /
   user folder / %TEMP%)?
3. **`0x140298b50` parser** (3417 B, behind `0x140298a70`):
   only if its file-I/O surface grows — read endpoint is closed.
4. Slot42 family (`0x1401c37b0` slots +0x150/+0x158/+0x160/+0x178):
   carried over, low priority.

### Symbols/types written this session
- `symbols/SYMBOLS-K.txt`: new entries for `0x1401838e0`,
  `0x140183cf0`, `0x1401f1ce0`, `0x1401f3300`, `0x1401f3570`,
  `0x1401f3250`, `0x1401f3d50`, `0x1401f3e90`, `0x140298a70`,
  `0x140564a10`, `0x140194070`, `0x14084df30`.
- `types/TYPES-K.h`: session-12 block — deferred owner object
  (ring0/registry+0x18/+0x30 sibling-or-holder, app +0xce5a0 vs
  menu +0xbdcf8 instances), generated-blob descriptor
  {u32+0, w+0x18, h+0x1a}, flush-ring offsets.
- Scratch: `scratch/s13_*.txt`, `scratch/s13_scan_out.txt`,
  `scratch/s13_census2_out.txt`, `scratch/s13_lea_owner_out.txt`.

## 2026-12-09 01:14 UTC — session 13 (concurrent-cycle reconciliation, geometry-ring third reader correction, compressor identity)

### What I looked at this session
- Note honestly: a parallel K cycle (loop overlap) landed session 12
  above at 01:13 covering the same ground (VFS writer family, deferred
  consumer) from the same `s13_*` scratch I reused as starting evidence.
  This session independently re-verified from fresh objdump slices
  (`scratch/s14_*.txt`) + python censuses (`s14_scan.py`,
  `s14_scan2.py`): the four writers `0x1401f1ce0/3300/3570/1838e0`,
  helpers `0x1401f3d50/3e90/1c30/3250`, copy-out `0x140183cf0`,
  doc writer `0x14020c120`, vehicle-area caller `0x1404c3f70`,
  compressor `0x140182380`, resource drain `0x1401b20d0`, deferred
  flush pair `0x14084df30/84e0f0`, factories `0x14084b0d0/0x1405e7b20`,
  tick `0x1408e08d0` candidates. Binary sha256 unchanged
  (`d854d698…c86e0`). Overlap: session 12 owns menu-side owner
  instances + named-blob wrapper; this entry adds only deltas/
  corrections (below). Fix for REJECTED.txt K line (`0x140852a58`
  inside-function) appended this session as a `label` line.

### Corrections to session 12 / earlier
- **Session-12 finding 6 missed a geometry-ring reader.**
  `0x1401b20d0` drains the mgr+0x1c8 ring: count `[rbx+0x1d8]`
  re-read gate at `0x1401b24b5`, per-element `idx=(head[+0x1d4]+i)%
  cap[+0x1d0]` via `divl` at `0x1401b24ca`, elem `items[+0x1c8][idx]`,
  **slot3 `call *0x18(%rax)` at `0x1401b24de`**, then frees the items
  array and zeroes items/cap/head (`0x1401b24f3–0x1401b250f`). Twin
  drains for rings at mgr+0x228 (`0x1401b2400–244c`) and mgr+0x168
  (`0x1401b2460–24ac`) precede it in the same function. This reader
  uses disp32 loads, not lea, so session 12's lea census missed it.
  Bounded claim stands amended: geometry-ring touches are insert
  (executes), binary-search removal (release), and this slot3 drain.
- **Pdata sizes**: `0x140183cf0` pdata entry is 272 B and
  `0x1401f3250` is 175 B (python pdata read this session), not
  528/431 B as in session 12 (r2-merged sizes). Entries themselves
  are correct in both symbol sets.
- **Flush execute arg triple**: consumer passes
  `(elem, &app+8, ring)` — third arg r8 = ring base at all 8 sites
  (`0x14084dfcb/e02e/e07e/e0cb`, `0x14084e16e/e1db/e22b/e26b`);
  session 12 recorded the first two. Executes' session-10 reading
  `(event, mgr)` should be read as (event, &app+8, ring) at the
  consumer boundary.

### Concrete findings (delta only; session 12 findings stand)
1. **Compressor `0x140182380` opened** (head; pdata-split body
   continues): aligned alloc `0x4df78` at `0x1401823bf` (null →
   `[out+0]=0`, return 0), doubling-grow output buffer via
   `0x1409b6b5c` at `0x14018247f`, 0x29-round bit-pack loop
   (`subl $1,-0x51(%rbp)` at `0x1401824ad`), then
   `0x1401821b0(alloc, callback 0x1401822d0, &state, 0x1080)` at
   `0x1401824c7`. This is the materialise step of generator
   `0x1401f3d50` (pixel loop via `0x140193150/0x1401932c0`, both
   in the TXTR/WAV stream-helper cluster). Blob format identity
   (PNG/zlib/other) still unproven.
2. **Writer caller endpoints verified**: `0x14020c120` doc writer
   writes via `0x1401f1ce0(out_temp, [mgr_holder+8], rel, &data)`
   at `0x14020c22f` (mine + session 12 agree); vehicle-area
   `0x1404c3f70` (160 B) builds data via `0x1404c39b0` then calls
   `0x1401f1ce0(rbp, [rdi+8], rsi, &temp)` at `0x1404c3fd8`;
   thumbnail path in `0x140602cb0`: lists user thumbnails dir,
   uploads `graphics/placeholder_file.txtr` (literal `0x140b19be8`),
   then writes generated blob to `"thumbnails/Default_Thumbnail.png"`
   (`0x140ba5ac0`) via `0x1401f3300` at `0x140603065` gated on
   `[rbp+0x58]==0`. So `0x1401f3d50` output is an image-encoded
   blob (PNG-by-name at this site; format proof still open).
3. **Flush pair structure pinned**: `0x14084df30` = 18 B pdata head
   (`mov rcx→rdi` at `0x14084df3f`) falling into the df42 block;
   stop-first variant calls thread-stop `0x14017cd90(this+0xce1a0)`
   at `0x14084df53`. Twin `0x14084e0f0` (29 B head: `rax=[this+0xce190]`,
   esi=0) falls into e10d block: A/B gated blocks identical gates to
   df42, C/D unconditional, `byte[this+0x331]=1` at `0x14084e284`,
   tail-jmp thread-start `0x14017ccc0` at `0x14084e29f`. Count field
   `[ring+0x10]` is **re-read every iteration** in all 8 loops
   (e.g. `cmp %esi,0x10(%rbx); jb` loop heads) — events enqueued by
   an execute into the same ring extend the drain.
4. **Tick candidates classified (negative)**: `0x1408e08d0`'s seven
   `call [reg+8]` sites are state-object virtuals (slot+8/+0x10 on
   `(%r14)` at `0x1408e0a18/a21` etc., slot+0x28 on `[rsi+0x9a20]`
   in the budgeted loop at `0x1408e0a71`), not deferred drains;
   resource processing there goes through E8 calls to the known
   `0x1401bxxxx` processors. No other tick-side consumer found.
5. **Conflicts review**: CONFLICTS.md K addresses (VFS family,
   file helpers, cef64f) re-checked against evidence — K names are
   evidence-backed; most disputes are same-function naming variants
   across lanes (G/J/I/F). No SYMBOLS-K changes made for conflicts
   beyond lines already present; overrides (if any) win by rule.

### Proposed fixes (write-ups only — nothing applied)
1. **Snapshot drain counts in the flush pair**: copy each ring's
   count before its loop (`0x14084df30`/`0x14084e0f0` blocks) so an
   execute that enqueues into the same ring cannot extend a
   state-transition drain unboundedly. Pairs with session-12 fix 2
   (budgeting). Risk: events enqueued during drain wait one flush
   cycle — they already would on the next state switch.
2. Session-12 fixes 1–4 and sessions 2–11 fixes stand unchanged.

### Exact next step for the following session
1. **Menu deferred consumer** (session-12 step 1): which of
   `0x140546180/0x140593cd0/0x1406bccd0/0x1405f6910/0x1402cd360`
   drains `state+0xbdcf8` ring0 slot+8, budgeted or not (J/H lane;
   K endpoint only).
2. **Generated-blob format**: read `0x1401821b0/0x1401822d0` +
   stream helpers `0x140193090/150/2c0` to prove/disprove PNG
   (session-12 step 2); also descriptor producers at
   `0x140602cb0/0x1407fdf70/0x1407c4720`.
3. **Geometry slot3 drain semantics** (coordinate H): objects in
   the +0x1c8 ring get slot3 (`upload_if_changed`) from
   `0x1401b20d0` and the items array is freed — confirm object
   deletion still goes through unload lists (no leak/double-free)
   in H's lifecycle map.
4. Slot42 family (`0x1401c37b0` slots +0x150/+0x158/+0x160/+0x178):
   carried over, low priority.

### Symbols/types written this session
- `symbols/SYMBOLS-K.txt`: REJECTED fix (`0x140852a58` label) + new
  entries for `0x1401f1ce0`, `0x1401f3300`, `0x1401f3570`,
  `0x1401f3d50`, `0x140182380`, `0x1401f3e90`, `0x1401f1c30`,
  `0x1401838e0`, `0x140183cf0`, `0x1401f3250`, `0x14084df30`,
  `0x14084e0f0`, `0x14020c120`, `0x140b92fd8` (several addresses
  also entered by concurrent session 12 — last line wins per
  GOAL.md, both sets evidence-backed).
- `types/TYPES-K.h`: session-12/13 block — `k_deferred_event_owner_30`
  (event ring +0x00, aux/registry ring +0x18) + writer signature note.
  (Concurrent session-12 types block also present; layouts agree.)
- Scratch: `scratch/s14_*.txt`, `scratch/s14_scan.py`,
  `scratch/s14_scan2.py`, outputs `s14_scan_out.txt`,
  `s14_scan2_out.txt`.

## 2026-12-09 01:17 UTC — session 14 (menu deferred consumer FOUND, PNG blob format PROVEN, geometry slot3 drain order closed, slot42 setter chain)

### What I looked at this session
- Executed session-13 next steps 1–3 plus a bounded pass at step 4
  (slot42). Methods: objdump slices (`scratch/s15_*.txt`: menu
  producers `0x140546180`/`0x140593cd0`/`0x1406bccd0`/`0x1405f6910`/
  `0x1402cd360` heads, consumer window `0x14083e3c0`, thunk windows
  `0x140a870a0`/`0x140a88da0`, helpers `0x140535940`/`0x1402104f0`/
  `0x1408f75c0`, PNG chain `0x1401821b0`/`0x1401822d0`/`0x140182380`
  full/`0x140193090–0x1401932c0`, slot42 `0x1401c37b0`+tail) plus python
  PE/.pdata censuses (`s15_scan.py` → `s15_scan_out.txt`: RIP-mem/leа
  census for owner disp 0xbdcf8 + vtable reads; `s15_bdcf8_all.txt`:
  all 13 disp32 occurrences; E8/E9 caller census for 9 targets) and
  existing slices re-read (`s13_1f3d50_3e90.txt`, `s14_1b20d0.txt`,
  `s14_602cb0_win.txt`). Binary sha256 unchanged
  (`d854d698…c86e0`). Overlap: F already mapped the shared deflate
  init/process cores (`0x1401821b0`/`0x140181e80` in its blob cores,
  PROGRESS-F) — this session adds the PNG wrapper around them;
  J/H own menu-state tick semantics (consumer recorded as endpoint).

### Corrections to earlier sessions
- **Blob format is PNG, proven** (sessions 12–13 "OPEN"): sig dwords,
  IHDR (13, BE w/h, depth 8, colour type 6), single IDAT, CRC32
  table `0x140b62510` (table[1]=`0x1db71064`), IEND tail — finding 2.
- **Session-12/13 `0x140182380` arg0 wording**: rcx is the temp
  *pixel buffer* (`[rsp+0x38]` from the temp desc), not a "gate
  field" — re-verified at `0x1401f3e28–30`.
- **Menu "registrants" of session 12 are producers, not drains.**
  `0x140546180`/`0x140593cd0`/`0x1406bccd0` *enqueue* release events
  into the owner ring (finding 1); the consumer is `0x14083e3c0`.
  Session-12 step-1's five candidates split: three producers, and
  `0x1405f6910`/`0x1402cd360` pass `&owner` down as an argument
  (r8→rdi in `0x1405f6910`, rdx→r14 in `0x1402cd360`) without
  draining in their heads read.

### Concrete findings
1. **Menu deferred consumer found: `0x14083e3c0`.** Body to
   `0x14083e417` (pdata size 24 is a fragment): owner =
   `state+0xbdcf8` (`lea 0xbdcf8(%rcx),%rbx` at `0x14083e3ca`),
   ctx = `state+8` (rsi). Full drain: while edi < `[owner+0x10]`
   (**count re-read every iteration**, `cmp 0x10(%rbx),%edi` at
   `0x14083e400`), idx = (head[+0xc]+edi) % cap[+8] (`divl` at
   `0x14083e3eb`), elem = items[idx], `call *0x8(%rax)` with
   (elem, ctx=state+8, r8=owner) at `0x14083e3fb`; then tail-jmp
   clear-delete `0x14089da60(owner)` at `0x14083e417`. No budget.
   **Zero E8/E9 callers** (census) — virtual dispatch: qwords for
   `0x14083e3c0` at `0x140b4da80` and `0x140b4da90` (python scan;
   neighbours `0x14083e2a0`/`0x14083e420`). Producers (all enqueue
   release events, vtable `0x140b83b98` {slot0 `0x140210d80`,
   slot1 `0x14020f1c0`}):
   - `0x140546180` (called from menu virtual `0x14083e2a0` at
     `0x14083e33e`): per entry of holder ring {items+0x20,
     cap+0x28, head+0x2c, count+0x30} calls
     `0x140535940([entry+0x90], owner, state+0x33e0, stack_ring)`
     (`0x140546204`), deletes the sub-object, clears both rings.
   - `0x140535940` (3 E8 sites): `[obj+0x18]+0x200` →
     `0x1401a4ec0`; `[obj+0x208]` wrapped (vtable `0x140b764c0`)
     pushed to ring at `state+0x33e0+0x30`; clears
     obj+0x268/+0x220/+0x238; `0x1402104f0(owner, obj+0x398)`.
   - `0x140593cd0`: `0x1408f75c0(owner, holder+0x30)` single-slot
     enqueue (36 sites generic), then wraps holder+0x40.
   - `0x1406bccd0`: wraps holder fields +0x00…+0x50 (6 slots),
     then ≥12× `0x1402104f0(owner, holder+0x78+i*8)`;
     `0x1402104f0` (87 sites) finds the named entry in the owner
     registry ring (+0x18, refcount `[entry+8]≤1`) and enqueues a
     release event per nonzero slot of its stride-0x48 sub-array.
   - Remaining owner refs (13 disp32 occurrences total): init
     mega-fn `0x14083a7b0` (passes `&owner` to builder
     `0x14020f8a0` at `0x14083dab2`, and twice to
     `0x1405f5c40`/`0x1405f5eb0` at `0x14083ac48`/`0x14083ac5e`),
     ctor `0x140898450`, dtor `0x14089a5c0`, and two no-pdata thunk
     blocks (`mov rcx,[rdx+0x50]; add rcx,0xbdcf8; jmp
     0x14020f840` at `0x140a870cc`, twin at `0x140a88dd0` with
     `[rdx+0x40]`) — state subobject reached via parent+0x50/+0x40.
2. **PNG encoder chain proven end-to-end (closes s12/s13 step 2).**
   - Pixel-desc helpers: `0x140193090(desc, format, w, h)` sets
     {format+0, buf+8, len+0x10=pitch·h, w+0x18, h+0x1a,
     pitch+0x1c = align4(w·bpp)} (bpp 1/3/4 for formats 1/2/3).
     `0x140193150` (get) / `0x1401932c0` (set) convert to/from RGBA
     at flipped index `(h−1−y)·pitch + x·bpp` (fmt1 replicate+FF,
     fmt2 +FF, fmt3 verbatim). Get/set pair in `0x1401f3d50` is a
     same-format copy (double flip = identity layout).
   - `0x140182380(pixels, w, h, *out_len)` (sole caller
     `0x1401f3e30`): deflate-init `0x1401821b0(state 0x4df78,
     cb 0x1401822d0, &out, 0x1080)`; per row processes a 1-byte
     filter (0) then `w*4` bytes via `0x140181e80`
     (`0x14018250f`/`0x14018252e`), finish flush=4 expecting 1;
     then writes PNG: sig (`0x474e5089`, `0x0a1a0a0d`), IHDR
     (len 13 BE, type `0x52444849`, w/h BE, `08 06 00 00`),
     CRC32 over IHDR (table `0x140b62510`), IDAT len+type
     (`IDA`+`0x54`), IDAT CRC loop (`0x140182840`), IEND literal
     `0x140b85088` (16 B) appended; `*out_len += 0x39` framing.
     `0x1401821b0` = deflate init (hash memsets 0x10000 unless
     packed bit15; shared with F's blob core `0x14017d880`);
     `0x1401822d0` = grow-append output callback (doubling from
     min 0x80, returns 0/1).
   - **Row stride is hardcoded `w*4`** (`lea (%rcx,%rcx,4)` at
     `0x1401824d7`): the encoder assumes RGBA8 input regardless
     of desc format. Observed producers are fmt3-only: thumbnail
     desc imm 3 at `0x140602f38` (constant pixel `0xff20160f`
     fill), and the second `0x140193090` site imm
     `mov $0x3,%edx` at `0x140801987` (texture node w/h at
     +0x60/+0x64, after a direct slot-1 call at `0x14080197a` —
     H-lane endpoint). A fmt1/fmt2 source would over-read rows.
3. **Geometry slot3 drain order closed (s13 step 3).** In
   `0x1401b20d0` the order per call is: unload lists (slot2+delete,
   e.g. +0xf0 loop at `0x1401b20f0`) → pending slot1 processing →
   slot3 ring drains +0x228 (`0x1401b2400`), +0x168
   (`0x1401b2460`), +0x1c8 (`0x1401b24b5` gate, `call *0x18(%rax)`
   at `0x1401b24de`), each freeing its items array and zeroing the
   header; tail-jmp `0x1401b19f0`. The +0x1c8 objects are the same
   geometry objects on the pending/done lists: slot3 uploads and
   frees CPU buffers; deletion still goes through refcount release
   (`0x1408d7ef0` removes from the sorted ring without deleting)
   → unload list (+0x1b0) → a later `0x1401b20d0`/`0x1401b1f60`
   slot2+delete pass. No leak/double-free shape found in this
   slice; count `[+0x1d8]` is re-read per iteration (slot3 does
   not insert into the ring, so extension requires an execute
   enqueuing mid-drain — not observed here).
4. **Slot42 chain shapes extended (bounded, still unnamed).**
   In `0x1401c37b0` (UGC ctx `0x140cc5690`): `+0x150`
   (appid `571490`, arg3) → handle; `+0x158` indirect
   (handle, `*arg4holder`) return unused; empty-string compare
   against arg5 holder gates `+0x160` (handle, `*arg5holder`);
   `+0x178` (handle, `((arg6byte^1)<<1)` ∈ {0,2}); tail copies a
   qword array from arg7 holder then `+0x180` (handle,
   &stack{ptr,len}), `+0x188` (handle, `*arg8holder`), `+0x190`
   (handle, `*arg9holder`) at `0x1401c396f`/`0x1401c3997`/
   `0x1401c39c4`. Every call re-runs `SteamInternal_ContextInit`
   (same hoisting note as s3 fix 2). API names not claimed.

### Proposed fixes (write-ups only — nothing applied, per GOAL.md)
1. **Snapshot the drain count in `0x14083e3c0`** (and, by the same
   pattern, the app flush pair of s13 fix 1): copy `[owner+0x10]`
   before the loop. Today an execute that enqueues into ring0
   extends the menu drain unboundedly (`cmp` at `0x14083e400`
   re-reads count). Pairs with s12 fix 2 (budgeting). Risk: events
   enqueued mid-drain wait one cycle — already true across calls.
2. **Guard the PNG encoder's RGBA8 assumption** (`0x140182380`
   row loop): assert/pass the desc format and use `pitch` bytes
   per row, or reject non-fmt3 sources in `0x1401f3d50` before the
   `w*4` deflate reads. Why: any future fmt1/fmt2 caller gets
   silently corrupt PNGs (row over-read) instead of a clean
   failure. Risk: none for current fmt3 producers.
3. Sessions 2–13 fixes stand unchanged.

### Exact next step for the following session
1. **Menu dtor ordering vs consumer**: `0x14089a5c0` clear-deletes
   ring0 unexecuted (s12) — confirm whether `0x14083e3c0` drains
   before dtor on all menu-exit paths (which vtable slot of the
   menu state calls it; slots at `0x140b4da80`/`0x140b4da90`).
   Coordinate J/H; K endpoint only.
2. **Thumbnail/other PNG producers**: audit the remaining
   `0x1401f3300`/`0x1401f3570` callers (`0x1407bcb40`,
   `0x1407dda90`, `0x1407c4720`, `0x1406e66e0`) for desc format —
   any non-fmt3 source triggers finding 2's over-read.
3. Slot42 family: shapes now cover +0x148…+0x190 as a setter
   chain; identities need the +0x148 CCallResult completion type
   (`0x1401c36f0` thunk) — low priority, optional.
4. `0x1401b19f0` one-step caller contexts in tick sel1 remain
   the only unbudgeted-drain exception to verify against s8
   finding 2 (coordinate C/H).

### Symbols/types written this session
- `symbols/SYMBOLS-K.txt`: new entries for `0x14083e3c0`,
  `0x140546180`, `0x140535940`, `0x140593cd0`, `0x1406bccd0`,
  `0x1408f75c0`, `0x1402104f0`, `0x1401821b0`, `0x1401822d0`,
  `0x140181e80`, `0x140193090`, `0x140193150`, `0x1401932c0`,
  data labels `0x140b62510`/`0x140b85088`; correction lines for
  `0x140182380` (PNG proven) and `0x1401f3d50` (pixel-buf arg).
- `types/TYPES-K.h`: session-14 block — menu owner consumer/
  producer flow, `k_image_pixel_desc` layout, slot42 chain shapes.
- Scratch: `scratch/s15_*.txt`, `scratch/s15_scan_out.txt`,
  `scratch/s15_bdcf8_all.txt`.

## 2026-12-09 01:22 UTC — session 15 (menu exit ordering resolved, PNG producers all fmt3, 6038a0 fixed-512 blend OOB candidate, tick sel1 budget verified)

### What I looked at this session
- Executed session-14 next steps 1, 2 and 4 (step 3 slot42 bounded
  negative, finding 4). Methods: python PE/.pdata/E8 censuses
  (`scratch/s16_scan.py`/`s16_scan2.py`/`s16_slot88.py` → `s16_*_out.txt`:
  vtable/COL/TD reads, RIP/disp32 censuses for inner fields
  +0x9a20..+0x9a50, caller census for the PNG/descriptor helpers) and
  objdump slices (`s16_menu_dtor.txt`, `s16_inner.txt`, `s16_menu_slots.txt`,
  `s16_beginframe.txt`, `s16_factory.txt`, `s16_setstate.txt`,
  `s16_tickhead.txt`, `s16_ticktail.txt`, `s16_tickmid.txt`,
  `s16_win*.txt` around every `0x1401f3300`/`0x1401f3570`/
  `0x1401f3250`/`0x1401f3d50` site, `s16_6038a0_full.txt`,
  `s16_b5228_init.txt`, `s16_getset.txt`). Cross-checked the shipped
  asset `game/rom/graphics/placeholder_file.txtr` header directly.
  Binary sha256 unchanged (`d854d698…c86e0`). Overlap: C/H already
  mapped the inner state machine and menu vtable (PROGRESS-C/H) —
  findings 1/3 add only the K-side drain/budget endpoints, verified
  independently; J owns tile-editor `0x140884d40` (finding 2d endpoint
  only).

### Corrections to earlier sessions
- **Session-12 fix 3 ("menu dtor execute-or-log") is narrower than
  stated** (finding 1): on the transition exit path the drain
  (`0x14083e3c0`) provably runs before the menu dtor. The
  clear-delete-unexecuted shape remains only on the inner-dtor
  (`0x14089ce60`) and staging-replacement paths.
- **Session-14 fix 2 (PNG encoder RGBA8 assumption) is latent-only:**
  every current producer supplies format 3 by construction (finding
  2). No non-fmt3 source exists in the shipped binary's call graph
  for `0x1401f3d50`.
- **`0x14083e2a0` (menu slot+0x18) is not just a producer**: it
  tail-jumps through slot+0x20 at its end (`0x14083e3b3`), so every
  slot18 call self-drains. Session-14's producer/consumer split
  stands, with this pairing added.

### Concrete findings
1. **Menu-exit ordering: drain precedes dtor on the transition path.**
   Menu vtable `0x140b4da60` (COL `0x140bf4338`, TD `0x140ce2cb0`
   `c_application_state_menu`, python-read): slot0 `0x14089a560`
   (scalar deleting dtor: calls `0x14089a5c0` at `0x14089a56f`, then
   sized free), slot+0x18 `0x14083e2a0`, slot+0x20 and slot+0x30 both
   `0x14083e3c0`. Tick sel4 branch calls `[9a20]` slot+0x30
   (`0x1408e0f95`) — the same drain function.
   - `0x14083e2a0` producers (`0x140546180`@`0x14083e33e`,
     `0x140593cd0`@`0x14083e351`, `0x1406bccd0`@`0x14083e390`) run,
     then `jmp *0x20(%rax)` at `0x14083e3b3` (rcx=this) tail-dispatches
     the drain. Slot18 therefore never returns with ring0 non-empty
     from its own enqueues.
   - Transition `0x14089cc00` (sole E8 site `0x14089c5dd`; selector
     `[inner+0x9a50]`): case 0 → slot+0x20 only on the state moved
     `[9a28]→[9a20]` (`0x14089cda9`), then resource drains
     `0x1401b2e90`/`0x1401b1f60` on `[9a20]+8`, then slot0-destroy of
     `[9a20]`/`[9a28]` (`0x14089cde5`/`0x14089ce02`); cases 2/3/4 →
     slot+0x18 (`0x14089ccfe`/`0x14089cc5d`) then slot+0x20 on `[9a20]`
     before destroy; **case 1 → neither** (jumps straight to resource
     drains at `0x14089cdb3`). All cases end with slot+0x18 +
     slot0-destroy on `[9a30]` (`0x14089ce1c`/`0x14089ce38`) — but
     `[9a30]` is the transition-state object (ctor slot+0x78
     `0x140897290` sets vtable `0x140b00550`, TD
     `mm_application_state_transition`, size 0xa80; slots
     +0x08..+0xb0 are all noop `0x14008fce0` except slot0 `0x1408de460`
     and +0xb8/+0xc0 `0x1401413b0`), so that tail destroys no owner ring.
   - Staging: tick tail (`0x1408e110f–0x1408e1276`) — if
     `[inner+0x10]!=0`, factory slot+0x88 `0x1408978c0(inner, arg2,
     id=[inner+0x10])` creates the state, old `[9a28]` is slot0-deleted
     (`0x1408e1149–1152`, no drain), new state stored to `[9a28]`
     (`0x1408e1155`), aux f0→`[9a38]`, d0→`[9a40]`, selector:=0
     (`0x1408e1276`). Factory ids (verified allocs/ctors):
     1=splash 0xb20 (`0x140897570`, vtbl `0x140b6c900`), **2=menu
     0xccbe0 (`0x140898450`)**, 3=game 0xce7c0 (`0x140899650`),
     4=tile_editor 0x9628 (`0x140899b30`), 5=0xb8080 (`0x140897a20`).
     So a menu enters via `[9a28]` staging; transition case 0 then
     slot20-drains it before destroy. Slot18 producers never run on
     that path — ring0 content executable there is only what ctor/
     slot10-equivalent queued beforehand (none found in slices read;
     menu ctor zeroes the rings, session 12).
   - Non-draining deletes (bounded): inner dtor `0x14089ce60`
     slot0-only destroys `[9a48,9a40,9a38,9a30,9a28,9a20]`
     (`0x14089ce95..0x14089cf54`) with no slot18/20 anywhere;
     begin-frame `0x140897330` slot0-replaces `[9a20]`/`[9a30]`
     (`0x140897430`/`0x14089745d`) — but those slots only hold splash
     (slot+0x80 `0x1408974f0`→`0x140897570`) / transition (above),
     neither class has the +0xbdcf8 owner ring, so no deferred loss
     on that path. Whoever calls menu slot+0x10 (`0x14083a7b0`
     mega-init, 0 E8 sites) was not found — inner stubs forward only
     slots ≥+0x40 (C's mapping); if slot10-queued mesh events sit in
     ring0 when the inner-dtor or staging-replacement path runs, they
     clear-delete unexecuted (next step 1).
2. **PNG producer audit complete: all descriptors are format 3.**
   Generator contract re-verified: `0x1401f3d50` loads
   `edx=[desc+0]` at `0x1401f3d8b` → `0x140193090(temp,fmt,w,h)` at
   `0x1401f3d91`; `0x140193090` pitch: fmt1=w, fmt2=3w, fmt3=4w
   (align4), other formats bail with pitch 0 / no alloc
   (`0x1401930b3` jne `0x140193142`). Per-writer desc provenance:
   - `0x1401f3300` (user folder): `0x140602cb0` desc `rbp-0x28`
     fmt3 imm (`0x140602f38`), w/h = texture `[tex+0x60/+0x64]`,
     inline fmt3 pitch, constant fill `0xff20160f`, writes
     `"thumbnails/Default_Thumbnail.png"`; `0x1407bcb40` desc
     `rbp-0x11` zeroed (`r12=0` stores `0x1407bcd80–90`) then fill
     helper `0x1407be050` (187 B: `movl $3,(%rdi)` at `0x1407be06f`,
     packed `0x2000200` w/h at desc+0x18 `0x1407be079`, len
     `0x100000`); `0x1407dda90` desc `rsp+0x30` zeroed then helper
     `0x1407dd9d0` (191 B: fmt3 `0x1407dd9ef`, `0x2000200`
     `0x1407dd9f9`, len `0x100000`), both render via sub-helpers
     (`0x1407be110`/`0x1407ddbd0`) + GL.
   - `0x1401f3570` (%TEMP%): app-init `0x1407c4720` desc `rbp+0x10`
     fmt3 imm `0x1407c56d5` + `0x2000200` `0x1407c56dc`, name
     `"workshop_preview.png"` (`0x140b0fb90` lea `0x1407c59d7`),
     then direct gen `0x1401f3d50` (same desc) → `0x1401838e0`
     (`0x1407c5b1b`/`0x1407c5b64`); mega-fn `0x1407fdf70` desc
     `rbp+0xf0` fmt3 via `0x140193090` edx=3 imm (`0x140801987`,
     w/h tex+0x60/+0x64), helper `0x1407dd9d0` at `0x140801a3a` or
     blend `0x1406038a0` at `0x140801a51`, writes temp at
     `0x140801a7c` and on success VFS-type3 via `0x1401f3250` at
     `0x140801b36` (same desc); menu mega `0x140824490` desc
     `rbp+0x20` fmt3 via `r13d` (`mov $3,%r13d` at `0x140825708`,
     stores `0x140825b1a`/`0x140825c20`, w/h tex dims, inline pitch,
     const fill), blend at `0x140825d09`, temp write `0x140825d61`
     + direct-gen→`0x1401838e0` (`0x140825e9f`/`0x140825ee9`);
     `0x140840b50` descs `rbp+0x200` fmt3 imm `0x140842ed4` →
     `0x140843066`, and `rbp+0x398` fmt3 imm `0x140845927` (w/h tex
     `[+0x60/+0x64]` `0x14084591b–21`), blend `0x1406038a0` at
     `0x140845a0b` → `0x140845a39`. All 3570 names are
     `"workshop_preview.png"`.
   - Direct-gen: `0x1406e66e0` (6962 B, sole caller `0x140891822`):
     desc = embedded `[mgr+0xb5228]` passed as stack arg
     (`[rsp+0x30]` store `0x140891802`; callee saves `[rbp+0xdd0]`→
     `[-0x30(rbp)]` at `0x1406e678a`); init at `0x140884d40` head:
     fmt3 `0x140884da3`, packed `0x4000400` (1024×1024) `0x140884db3`,
     inline pitch/alloc. Renders, uploads desc buf via
     `glTexImage2D` (`0x1406e8091`), gen at `0x1406e80de` →
     `0x1401838e0` dl=3 (`0x1406e8124`), name `"tile_color.png"`
     (`0x140b06918`). `0x1406038a0` (1740 B) blends its own local
     fmt3 const-fill desc into the caller desc via pixel get/set
     (`0x140603dd5`/`0x140603e98`) over a **hardcoded 512×512 loop**
     (`cmp $0x200` at `0x140603e9f`/`0x140603ead`); it never stores
     through the caller desc pointer except via get/set.
   - **OOB candidate (new):** get/set fmt3 index math is signed and
     unchecked — `((h−1−y)·w+x)·4` (`0x14019318a–198` get,
     `0x1401932fa–30d` set, `cltq`/`movslq`, no bounds). The
     `0x140824490` desc can be 128×128: branch 1 loads
     `"graphics/placeholder_file.txtr"` (`0x140b19be8` at
     `0x140825ac9`; shipped file verified 128×128 fmt3, 21925 B) →
     slot1 → desc w/h = tex dims (`0x140825b11–23`). That desc then
     reaches the 512² blend at `0x140825d09`: y=128..511 gives
     negative row offsets (to ≈ −196 KB from buf), x spill rows
     over the 64 KB alloc. Whether branch 1 is taken at runtime
     depends on the memcmp-flag at `0x140825847`/`0x140825884`
     (`bl==0` → branch 2, other object dims) and a sub-branch
     (`0x1401ad4a0` fmt2 512² path at `0x140825a98` vs placeholder)
     — trigger not proven this session, mechanism proven. The
     `0x140801a51` blend site is 512-gated (dims==0x200 check
     `0x140801893–9a3`, else `0x1407dd9d0` rebuilds 512²); the
     `0x140845a0b` site desc dims = tex dims (unproven 512).
3. **Tick sel1 budget for `0x1401b19f0` verified (s14 step 4).**
   Exactly 2 sites binary-wide (census): E8 `0x1408e0e4b` (tick
   `0x1408e08d0` sel1 branch, selector==1 entered at `0x1408e0d6d`)
   and E9 tail `0x1401b252a` in `0x1401b20d0`. Sel1 flow: `[9a30]`
   slot+0x30 + `0x1401b20d0([9a30]+8)` (`0x1408e0de9`/`0x1408e0dfb`);
   if `[9a20]==0` → `0x1408ef6f0` (selector:=2); else if `[9a30]`
   slot+0xc0 (`0x1401413b0`) returns false → skip to common tail;
   else loop `0x1401b19f0([9a20]+8)` while `al!=0` and
   `time(0x140174e40) − start < 10` (`cmp $0xa` at `0x1408e0e2f`/
   `0x1408e0e5b`, start taken `0x1408e0e21–28`); `al==0` →
   `0x1408ef6f0`, timeout → common tail (selector unchanged).
   So the sel1 resource processing is wall-budgeted ≈10 ms/tick;
   no other tick caller exists.
4. **Slot42 thunk bound (step 3, negative):** completion
   `0x1401c36f0` copies exactly 0x18 result bytes to obj+0x30
   (`movups`+`movsd` `0x1401c36fd–09`), sets complete/failed at
   +0x28/+0x29; twin `0x1401c3710` copies 0x10 bytes. Neither reads
   any result field. `0x1401c36f0` has 0 E8/E9 sites (data-only,
   stored at `[obj+0x20]` `0x1401c377e`). Slot identities remain
   shapes-only; naming them needs the result consumer, not the thunk.

### Proposed fixes (write-ups only — nothing applied, per GOAL.md)
1. **Clamp the `0x1406038a0` blend loop to the caller desc size**
   (loop bounds `0x140603e9f`/`0x140603ead`): iterate
   `min(512, desc_w)` × `min(512, desc_h)` (desc+0x18/+0x1a), or
   skip the blend when the caller desc is not 512². Why: get/set
   have no bounds checks (finding 2), so the 128×128 placeholder
   desc takes signed OOB heap accesses up to ~196 KB below its
   buffer; on 512² callers behaviour is identical. Risk: low.
   Companion: add bounds checks to `0x140193150`/`0x1401932c0`
   (signed index, `x<w && y<h` reject) — protects every other
   caller (`0x1401f3d50` copy loop is in-range by construction).
2. **Inner-dtor drain (narrows session-12 fix 3):** in
   `0x14089ce60`, before slot0-destroying `[9a28]`/`[9a20]`, call
   slot+0x20 (drain) — or log if ring0 count `[owner+0x10]!=0`.
   Transition already drains (finding 1), so this only covers
   shutdown-without-transition. Risk: medium (shutdown ordering,
   C/H lane).
3. **Assert fmt3 in `0x1401f3d50`** before `0x140193090`
   (`0x1401f3d8b`): reject/log format≠3 instead of feeding a
   pitch-0 temp desc to the pixel loop (today unreachable — all
   producers fmt3 — but documents the encoder contract of
   session-14 fix 2). Risk: none.
4. Sessions 2–14 fixes stand unchanged except as amended above.

### Exact next step for the following session
1. **Menu slot+0x10 callers:** who dispatches `0x14083a7b0` on a
   menu object (0 E8 sites; inner stubs forward ≥+0x40 only)?
   Determines whether slot10-queued ring0 mesh events can exist at
   inner-dtor/staging-replacement time (finding 1 caveat).
   Coordinate C (slot mapping) — K endpoint only.
2. **Blend trigger frequency:** resolve the `0x140825847` memcmp
   operands + the `0x140825a98` sub-branch condition in
   `0x140824490` — how often is the 128×128 placeholder desc
   actually blended at `0x140825d09`? Also tex dims at the
   `0x140845a0b` blend site (which texture feeds `[r12+0x60/+0x64]`).
3. **Transition-state slot+0xc0 `0x1401413b0`:** what bool does it
   return (gates sel1 loop, finding 3)? Only if cheap; C/H lane.
4. Slot42 family: shapes closed unless a result consumer is named
   upstream — leave.

### Symbols/types written this session
- `symbols/SYMBOLS-K.txt`: new entries for `0x14089a560`,
  `0x14089a5c0`, `0x1406038a0`, `0x1407be050`, `0x1407dd9d0`.
- `types/TYPES-K.h`: session-15 block — inner state pointers
  ([9a20] splash / [9a28] factory staging / [9a30] transition /
  [9a38] aux / [9a40] + [9a48] d0 pair, selector +0x9a50 writes),
  factory id→class map, PNG producer desc table (all fmt3),
  blend OOB note.
- Scratch: `scratch/s16_*.txt`, `scratch/s16_scan_out.txt`,
  `scratch/s16_scan2_out.txt`, `scratch/s16_slot88_out.txt`.


## 2026-12-09 01:27 UTC — session 16 (REJECTED fix + .bin writer/dispatcher spot-check)

### What I looked at this session
- Read `FOCUS.md`, `GOAL.md`, full `PROGRESS-K.md` tail (sessions 1–15), and
  `symbols/REJECTED.txt`. Binary identity unchanged
  (`d854d69835917fc538e1a47216679729d26550ac96f94fead69109d8480c86e0`,
  sha256sum rechecked). No r2/REA; used `objdump -d` slices only (scratch:
  `worker-K/scratch/s17_1f0f90.txt`, `s17_554680.txt`,
  `s17_menu_8257.txt`).
- Overlap check: `symbols/REJECTED.txt` had one K line
  (`SYMBOLS-K.txt:92: queue_entry_type15_send_all_mount_files: 0x140852a58
  is inside the function at 0x140851de0, not a function entry`); fixed below.
  CONFLICTS.md/overrides.txt had no K entry requiring action.

### Corrections / maintenance
- **REJECTED.txt fix (K):** appended a corrected `label` line for
  `0x140852a58` to `symbols/SYMBOLS-K.txt` (last-line-wins). The address is a
  case block inside `0x140851de0` (jump-table case 14 = type 15), not a
  function entry. Evidence unchanged from session 5.

### Concrete findings (evidence-backed, partial)
1. **`0x1401f0f90` is a `.bin`-writing helper (not a confirmed DeleteFileW
   terminator in the inspected window).** Session 1 noted "ends in
   DeleteFileW after referencing the \".bin\" literal (0x140b93020)" — that
   was not confirmed in this slice; no `DeleteFileW` call appears in the
   `0x1401f0f90..0x1401f1260` window inspected.
   Evidence (objdump): prologue at `0x1401f0f90` saves rbx/rbp/rsi/rdi/
   r12-r15, frame `sub $0xe0,%rsp`. It copies the input name string (arg r8,
   ptr at `[r8+0]`, len at `[r8+8]`, copied via `memcpy` at `0x1401f1006`;
   len in `ebx/r14d`). It computes an encoded output size using two
   multiply/shift sequences (`imul $0x6e` / magic `0x51eb851f` path yielding
   `r13d`, and `0x8421085` path yielding `r8d`) and takes `min` (`cmovbe` at
   `0x1401f105c`), allocates with `0x1409b6adc` (align 0x10), encodes via
   `0x14017d880(rcx=outBuf, rdx=&outLen, r8=src, r9=srcLen)` at
   `0x1401f1093`, then builds a blob: allocs `r13d+0x14` bytes, formats a
   0x14-byte header via `0x140184de0` at `0x1401f10c8` (`movups` stores 16
   bytes to `rdi+0`, stores orig len `r14d` to `rdi+0x10` at `0x1401f10d4`),
   then copies encoded bytes to `rdi+0x14` (`memcpy` at `0x1401f10e2`).
   It then appends `".bin"` to the path/name: copies the base name, writes 4
   bytes from literal `0x140b93020` and 1 byte from `0x140b93024`
   (`0x1401f1161-0x1401f1171`), and calls the user-folder file writer
   `0x1401f1320(rcx=rsi /*mgr*/, rdx=&nameString, r8=&blobData, r9d=0)` at
   `0x1401f1184` (flag 0 = user-folder-relative path, consistent with
   session 2/3 convention). After cleanup it continues into a mount-wait/lock
   sequence (`0x14095e8d0` lock at `0x1401f11be`, condvar wait on
   `[rsi+0x98/0x9c]`, then builds a path via `0x14017b5c0`/`0x1401f43e0`/
   `0x1408f6d10` and calls IAT `*0x140a971e8` at `0x1401f124f`) — function is
   larger than the inspected window; the post-write block's purpose (and
   whether any later DeleteFileW exists) is unresolved.
   **Not resolved:** full function extent/end, exact encoder identity of
   `0x14017d880`/`0x140184de0` (size formula suggests base64-like/text
   encoding, but not proven here), and the post-write IAT call target name.

2. **`0x140554680` is a type-dispatched read helper (VFS vs user-folder).**
   Evidence (objdump `0x140554680-0x140554860`): takes
   `(rcx=mgr/rsi, rdx, r8=pathSource/r15, r9, stack type byte at
   [rbp+0x230]=ebx, stack path/name at [rbp+0x218]=r14)`. It normalizes a
   name into a temp wide string, then branches on `cmp $0x4,%ebx` at
   `0x1405546f1`:
   - type == 4: calls `0x1401f16f0(rcx=r12, rdx=r14, r8=&outBuf)` at
     `0x140554703` (user-folder read path; callee not disassembled this
     session).
   - type != 4: normalizes `'\\'`->`'/'` via `0x14017bcd0` (`"/"` at
     `0x140b851a4`, `"\\"` at `0x140b0f11c`), resolves via
     `0x140182dd0(ecx=bl type, rdx=normalizedPath, r8=&resolvedOut)` at
     `0x1405547a3`, then reads via
     `0x140183bc0(rcx=r12, edx=bl, r8=&resolvedPath, r9=&outBuf)` at
     `0x140554751`; success is `sete al` on `0x140183bc0`'s `al==0` return
     (`test %al,%al; sete %al` at `0x140554756-0x140554758`).
   On success it continues to build a full normalized path string (again
   replacing `\\`->`/`, and for type==4 joining user-folder base from
   `0x1401f43e0` with the relative path) — purpose of that post-read path
   build not fully traced in this slice.
   This confirms the session-2 cross-cutting convention: type 4 = user-folder
   path, others go through the VFS resolver+read wrapper.

### Proposed fixes (write-ups only — nothing applied, per GOAL.md)
- No new fix this session. Session 1 "DeleteFileW at end of 0x1401f0f90"
  claim should be treated as unconfirmed until the full function is
  disassembled (it may be accurate later in the function).

### Exact next step for the following session
1. Fully disassemble `0x1401f0f90` (continue past `0x1401f1260` to its ret)
   to settle: does it delete a `.bin`/temp file (confirming or correcting
   session 1), and what is the post-write lock+path+IAT-`0x140a971e8` block
   doing? Name the IAT target by reading the import table.
2. Disassemble `0x1401f16f0` (type-4 read callee used by `0x140554680` at
   `0x140554703`) to confirm mode/return convention and whether it uses
   `0x1401f1900`/`0x1401f1650` (text "r" vs binary) — K-scope file-read path.
3. If time remains: identify callers of `0x140554680` (xrefs) to map which
   asset/load systems use this dispatcher (save/vehicle/other).
## 2026-12-09 02:05 UTC — session 17 (0x1401f0f90 fully resolved, 0x1401f16f0 dissected, 0x140554680 callers mapped)

### What I looked at this session
- Read FOCUS.md, GOAL.md, prior PROGRESS-K (sessions 1–16), checked
  `symbols/REJECTED.txt` (clean for K since session 16 fix), CONFLICTS.md and
  overrides.txt (no K action). Binary sha256 re-verified unchanged
  (`d854d698…c86e0`). No r2 `aaa` run this session — all work was objdump-based
  per session 16 precedent.
- Executed all three session-16 next steps:
  1. Full disassembly of `0x1401f0f90` (0x1401f0f90–0x1401f130c, written to
     `worker-K/scratch/s17_1f0f90_full.txt`).
  2. Full disassembly of `0x1401f16f0` (0x1401f16f0–0x1401f18fd).
  3. E8 rel32 census for `0x140554680` (5 sites) + pdata function attribution
     (`s17_callers.py`, `s17_pdata.py`).
- IAT target at `0x140a971e8` identified via python PE import-table parse:
  `KERNEL32.dll!DeleteFileW`.

### Corrections to earlier sessions
- **Session 1 finding note on `0x1401f0f90`** ("ends in DeleteFileW after
  referencing the `.bin` literal") is now confirmed and refined: DeleteFileW
  (IAT 0x140a971e8) is called at `0x1401f124f`, and it deletes the
  **original** (non-`.bin`) path — `userfolder + base_name` — not the `.bin`
  sidecar. The `.bin` is written first (`0x1401f1184` via `0x1401f1320`),
  then the original is removed. So the helper is a convert-and-replace, not a
  terminator/cleanup-only step. Session 16's "unconfirmed" caveat is closed.
- **Session 16 finding 1's "post-write lock+path+IAT block"** is now identified
  precisely: VFS manager mount-ready gate (lock `0x14095e8d0` at `0x1401f11be`,
  condvar wait on `[mgr+0x98/0x9c]`, unlock `0x14095e8f4` at `0x1401f1209`),
  then `convert_narrow_string16_to_wide` (0x14017b5c0) of the base name,
  `resolve_user_data_path` (0x1401f43e0) for the user-folder base, concat via
  `0x1408f6d10`, SSO-aware buffer select (`cmp [rax+0x18],8` at
  `0x1401f1245`), then `DeleteFileW`. No `.bin` suffix in the deleted path.

### Concrete findings
1. **`0x1401f0f90` fully resolved — `write_encoded_bin_and_delete_original`.**
   Signature `(mgr, base_name /*k_string16* rdx*/, source_data /*k_data16* r8*/)`.
   Flow: copies source data into a 0x10-aligned buffer (`0x1409b6adc`), encodes
   via `0x14017d880` (out len in `[rbp-0x79]`), computes `min` of two size
   estimates (`0x8421085` magic path → r8d, `imul 0x6e` + `0x51eb851f` path →
   r13d, `cmovbe` at `0x1401f105c`), allocates `r13d+0x14` bytes, formats a
   16-byte header via `0x140184de0` (stored to `rdi+0`), writes orig len
   `r14d` (source len) to `rdi+0x10`, copies encoded bytes to `rdi+0x14`.
   Then appends `".bin"` (`0x140b93020` 4 bytes + `0x140b93024` NUL) to a copy
   of base_name and writes the blob via `0x1401f1320(mgr, &name, &blob, flag=0)`
   at `0x1401f1184` (user-folder relative, text `"w"`). On completion frees
   temps, then deletes the original path under the user folder via DeleteFileW.
   Returns `r13b` (the write result) at `0x1401f12e2`. This is the write half
   of a convert-to-`.bin` + delete-original scheme; the read half is
   `0x1401f16f0` (finding 2). Encoder identity (`0x14017d880`/`0x140184de0`)
   not proven here — size formula suggests a text/base64-like encoding but is
   not claimed.

2. **`0x1401f16f0` fully resolved — `read_bin_sidecar_or_original`.**
   Signature `(mgr, base_name /*k_string16* rdx*/, out_buf /*k_string16* r8*/)`.
   Flow: builds `<base_name>.bin` (same append pattern), reads it via
   `0x1401f1900(mgr, &name, &tmp, flag=0)` at `0x1401f17a2` (user folder,
   text `"r"`). On success and `tmp_size >= 0x14`: copies 16 header bytes to
   `rbp-0x18`, reads `orig_len` from `tmp[0x10]` (r15d), calls
   `0x140184de0(rcx=tmp+0x14, rdx=size-0x14, r8=&rbp-0x28)` to decode the
   header, then verifies the 16 header bytes equal `rbp-0x28` (memcmp loop
   `0x1401f1800`, 16 bytes) — i.e. the sidecar's header must match the
   requested base name. On match, allocates `r15d` bytes (`0x1409b6adc`) and
   decompresses via `0x14017dd50` into out_buf, storing `r15d` as the result
   length (`[r12+0x8]` at `0x1401f1871`) with NUL terminator. On any read/
   validate failure (bl=0 at `0x1401f184f` or header mismatch), falls back to
   reading the original `base_name` via `0x1401f1900` at `0x1401f1861` and
   copies its bytes into out_buf. Returns `bl` (success) at `0x1401f18d7`.
   This is the read half paired with finding 1: prefer the encoded sidecar when
   present and valid, else the raw file. Note the sidecar read goes through
   text-mode `0x1401f1900`, so a `.bin` containing CRLF/0x1A is subject to the
   same translation bug as the tile side-file (session 2/3 fix 3) — the
   16-byte header compare would then fail and it falls back to the original.

3. **`0x140554680` callers mapped (dispatcher for VFS-vs-user reads).**
   E8 census found exactly 5 call sites, attributed via pdata:
   - `0x140573e60` — pseudo-data tile loader region (0x14057xxxx), unnamed
     here; K-scope read helper usage.
   - `0x1405d0b00` — unnamed (0x1405dxxxx).
   - `0x140726f30` and `0x140727170` — unnamed (0x14072xxxx), two distinct
     functions in the same module region.
   - `0x140855e20` — A's host applier (already known, endpoint only).
   The dispatcher confirms the session-2 convention: type==4 → user-folder read
   via `0x1401f16f0` (now resolved, finding 2); type!=4 → VFS resolve via
   `0x140182dd0` + read via `0x140183bc0`, success = `sete` on its
   `al==0` return. All five callers feed asset/vehicle/mod data through this
   dual path, so the `.bin` sidecar scheme (findings 1–2) is reachable from
   tile, vehicle and mod-download pipelines, not just save files.

### Proposed fixes (write-ups only — nothing applied, per GOAL.md)
- No new fix this session. The findings refine the existing convert-to-`.bin`
  scheme (proposed fixes 1–6 from sessions 2–4 stand). One observation worth
  recording for the human reviewer: `0x1401f0f90` deletes the original after
  writing the `.bin` but does not check the write's return before deleting
  (it stores `r13b` and returns it, but the DeleteFileW at `0x1401f124f` runs
  unconditionally regardless of `r13b`). A failed write would therefore still
  delete the source file. Proposed (low priority, defensive): gate the
  DeleteFileW on `r13b != 0`. Risk: if a caller relies on the delete happening
  even on partial write (unlikely given the return value), behaviour changes.

### Exact next step for the following session
1. Name the three unnamed callers of `0x140554680` (0x140573e60, 0x1405d0b00,
   0x140726f30/0x140727170) by reading their function bodies/strings — they
   sit in tile/vehicle/asset regions and will tell us which pipelines actually
   exercise the `.bin` sidecar scheme. Coordinate with C (mesh) / A (vehicle)
   before naming.
2. Investigate whether `0x1401f0f90`'s callers pass the original path or a
   derived name, to determine whether the scheme is a per-asset cache or a
   save/migration step; the encoder identity (`0x14017d880`) and header format
   (`0x140184de0`) are the keys to that.
3. Re-check `symbols/REJECTED.txt` next session for any new K rejections
   (none expected; last-wins correction lines are in place).

### Symbols/types written this session
- `symbols/SYMBOLS-K.txt`: new entries for `0x1401f0f90`
  (`write_encoded_bin_and_delete_original`), `0x1401f16f0`
  (`read_bin_sidecar_or_original`), and data label `0x140a971e8`
  (`iat_deletefilew` → KERNEL32!DeleteFileW).
- No new types this session (layouts for `0x1401f0f90`/`0x1401f16f0` reuse
  `k_string16`/`k_data16` already in TYPES-K.h).

## 2026-12-09 02:12 UTC — session 18 (unnamed 0x140554680 callers classified; .bin sidecar encoder identity closed; MD5 header corrected)

### What I looked at this session
- Re-read session-17 next steps and the .bin writer/reader slices. No new r2
  run; objdump slices + python PE/.pdata censuses only. Binary sha256 unchanged
  (`d854d698…c86e0`).
- Classified the five call sites of the dual-path dispatcher `0x140554680`
  (session-17 finding 3) by function body/strings.
- Traced the writer's compression/header calls to close encoder identity:
  `0x14017d880` (deflate, shared with PNG core) and `0x140184de0` (MD5).
- Re-checked `REJECTED.txt` (still only the pre-fixed K line; no new
  rejections). CONFLICTS/overrides: no K action.

### Corrections to earlier sessions
- **Session-17 finding 2 wording corrected:** the 16-byte `.bin` header is
  the **MD5 of the compressed payload**, not a match against `base_name`.
  Writer calls `0x140184de0(rcx=rbx compressed buf, rdx=r13d compressed
  len, r8=&rbp-1)` at `0x1401f10c8` and stores the 16 digest bytes to
  `rdi+0`; reader copies `sidecar[0..15]` to `rbp-0x18`, computes
  `MD5(sidecar+0x14, size-0x14)` into `rbp-0x28`, then memcmps 16 bytes
  at `0x1401f1800`. Session-17's "validates 16-byte header against base
  name" is wrong; the integrity check is payload-MD5. Symbol line for
  `0x1401f16f0` corrected (last-wins) this session.

### Concrete findings
1. **Dispatcher callers classified (`0x140554680`, 5 sites).**
   - `0x140573e60` (tile/debris region): strings `'data/debris/'`
     (`0x140b93bf8`) and `'.xml'` (`0x140b0f11c`); calls the dispatcher
     at `0x140574566`. Uses type-4 → user-folder read/write path.
   - `0x1405d0b00` (0x1405dxxxx helper): no asset strings in the
     inspected window (only constants); calls dispatcher at
     `0x1405d1721`. Pipeline unnamed this session.
   - `0x140726f30` / `0x140727170` (vehicle/asset region): the latter
     references `'vehicle_%u.xml'` (`0x140ba3520`) and calls dispatcher at
     `0x140727003`/`0x14072754d`. Both feed asset data through the dual
     path.
   - `0x140855e20`: A's host applier (already known; endpoint only).
   Conclusion: the `.bin` sidecar scheme is reachable from tile/debris,
   vehicle and save/scene pipelines, not only save files (session-17
   finding 3 stands, with names attached to two of the four unnamed
   callers).

2. **`.bin` sidecar encoder identity closed.**
   - `0x14017d880` = **deflate compressor** (shared core with the PNG
     encoder): init `0x1401821b0` at `0x14017d91b`, process
     `0x140181e80` at `0x14017d98e`/`0x14017d9fc`; allocates a
     `0x4df78` state and uses a `0x7080` window; returns compressed
     length in `[rbp-0x79]` (write side) / out-len. Same core used by
     MP compressor `0x14021ce40` and PNG `0x140182380`.
   - `0x14017dd50` = **inflate decompressor** (counterpart; calls
     `0x14017da90` + callback trampolines `0x14017d850`/`0x14017d870`);
     used by the sidecar reader and MP decompressor `0x14021cf70`.
   - `0x140184de0` = **MD5 hash** of `(src, len)` into a 16-byte digest
     (constants `0x67452301`/`0xefcdab89`/`0x98badcfe`/`0x10325476`,
     update `0x140184a50`, finalize `0x140184b40`, copy `0x140184bf0`).
     This is the sidecar's header, i.e. an integrity digest of the
     compressed payload — not a name hash.
   - Layout confirmed: `md5[16] @ +0`, `orig_len u32 @ +0x10`,
     `deflate payload @ +0x14`. Writer allocates `compressed_len + 0x14`
     (`0x1401f109c`/`0x1401f10a2`), fills digest + orig len, memcpy
     payload (`0x1401f10db`); reader requires size ≥ 0x14, verifies digest,
     then inflates payload into `out_buf` (storing `r15d` orig len at
     `out+8`).

3. **`0x1401f0f90` write sites inside the dispatcher (`0x140554680`).**
   Two of the five `0x1401f0f90` calls are inside the dispatcher itself
   (`0x140554c96`, `0x140555354`), one per branch of its type switch:
   each builds a `.bin` sidecar from data already loaded through the
   dual path. So the dispatcher both reads (type 4 vs VFS) and
   convert-and-replaces the original with a compressed sidecar.

4. **Remaining `0x1401f0f90` callers.**
   - `0x1405f4c50` (already named save/scene thread task): writes
     `oil_spill_state.bin` / `tree_state.bin` under `saves/…/scene`
     (session-17 finding 3).
   - `0x140784e30` and `0x1407857d0`: unnamed asset pipelines in the
     `0x14078xxxx` region (the latter references `active_research` /
     pyramid/wedge names via `0x140b7a9a8`). Pipeline identity and
     whether the sidecar is read back on load remain open.

### Proposed fixes (write-ups only — nothing applied, per GOAL.md)
1. Session-17 proposed fix (gate `DeleteFileW` on `r13b`) still stands
   and is now sharper: the writer computes the payload MD5 *before*
   deleting, so a failed deflate/write leaves the original deleted while
   the (possibly partial) sidecar remains. Gate the delete at
   `0x1401f124f` on `r13b != 0`. Risk: low.
2. Sidecar read path `0x1401f16f0` uses text-mode `0x1401f1900` ("r"):
   a sidecar whose deflate stream contains CRLF/0x1A would fail the
   MD5 check and fall back to the original — benign, but it means the
   optimization silently no-ops on those inputs. Either open the sidecar
   in binary mode or document the fallback. Extends session-2/3 fix 3.
3. Sessions 2–17 fixes stand unchanged.

### Exact next step for the following session
1. Name `0x140784e30` / `0x1407857d0` and determine whether their
   `.bin` sidecars are read back on the load path (coordinate A/C before
   naming; K endpoint only). Also settle `0x1405d0b00`'s pipeline.
2. Audit the dispatcher's two write sites (`0x140554c96`/`0x140555354`)
   for which asset types get sidecarred and confirm the original-delete
   safety against the type-4 vs VFS branch.
3. Slot42 family stays shapes-only (low priority); 0x1401b19f0
   one-step caller contexts remain the only unbudgeted-drain exception
   to verify (coordinate C/H).

### Symbols/types written this session
- `symbols/SYMBOLS-K.txt`: new entries for `0x14017d880`
  (`deflate_compress_bytes`), `0x14017dd50`
  (`inflate_decompress_bytes`), `0x140184de0` (`md5_hash_bytes`); corrected
  last-wins line for `0x1401f16f0` (MD5 of compressed payload, not
  base-name match).
- `types/TYPES-K.h`: session-18 block — `k_bin_sidecar_blob` layout,
  MD5 helper signature, deflate helper sharing note.
- Scratch: reused `scratch/s17_*.txt`; new slices
  `scratch/s18_573e60.txt`, `s18_5d0b00.txt`, `s18_726f30.txt`,
  `s18_727170.txt`.

## 2026-12-09 14:36 UTC — session 19 (spawn-path .bin writers named via F/A corroboration, dispatcher write sites audited, 0x1405d0b00 pipeline settled as spawn dispatch)

### What I looked at this session
- Executed all three session-18 next steps. Methods: python PE/.pdata
  censuses (`scratch/s19` reuse + fresh `bytes.find` E8/E9 rel32 scan with
  pdata attribution) and objdump slices (`s20_784e30_full.txt` full
  0x140784e30, `s20_7857d0_big.txt` full 0x1407857d0 to its int3 at
  0x140787539, `s20_554680_full.txt` full dispatcher 0x140554680,
  `s20_5d0b00_full.txt` full 0x1405d0b00, `s20_783f30.txt` head of
  0x140783f30). Binary sha256 unchanged (`d854d698…c86e0`). Overlap:
  F owns the spawn-apply identity of `0x140784e30`/`0x1407857d0`
  (PROGRESS-F sessions 45–47, SYMBOLS-F lines 183–184/200) and A the
  `0x1405d0b00` case-0xc analysis (PROGRESS-A 01:14) — K records only
  the `.bin` disk endpoints and the dispatcher write-site audit;
  CONFLICTS.md lists A-vs-F for both spawn functions (no K line added
  for them this session; F's corrected names stand unopposed by K).
  REJECTED.txt re-checked: only the pre-fixed K line and one B line.

### Corrections to earlier sessions
- **Session-18 finding 4's string evidence was misread.** The literal at
  `0x140b7a9a8` is interior to a pointer table (python-read:
  `…40 06 22 40 01 00 00 00` then `"active_research"` at +8,
  `"06_pyramid_2"`, `"05_wedge_2"`, `"08_wedge_4"`,
  `"07_invpyramid_2"`…). These are component-definition name literals
  in `.rdata`, not references from `0x1407857d0` (no lea to
  `0x140b7a9a8` exists in either spawn slice). Session-18's
  "references active_research/pyramid/wedge names" is withdrawn;
  the functions' identities are established by F's sole-caller/cost
  evidence below, corroborated independently here.

### Concrete findings
1. **`0x140784e30` (2452 B) and `0x1407857d0` (7529 B) are the host
   spawn-apply + spawn-register pair (F's corrected names adopted;
   A's `save_scene_*` backfill superseded).** K census re-verified:
   `0x140784e30` has exactly one E8 site (`0x14086abe8` in
   `0x14086a4c0`, the ce338 subtype-0xe drain); `0x1407857d0` exactly
   one (`0x1407854e7` in `0x140784e30` BranchB). The `.bin` endpoints
   inside them (K lane):
   - `0x140784e30` BranchB (after blob decompress via `0x14021cf70`
     at `0x1407853bc`): builds a data buffer via `0x1404c39b0`
     (`0x140785429`, rcx=`[rsp+0x58]`, rdx=`game+0x64d0`,
     r8=`game+0xbb670`, r9=`&rsp+0x40`), then
     `0x1401f0f90(rcx=[rsp+0x60]+8, rdx=rsi, r8=&rsp+0x40)` at
     `0x14078543f` where rsi = name from `0x1404c9060`
     (`0x1407853fa`, edx=`[rsi+0xc4]`) — i.e. the spawned vehicle's
     serialized data is sidecarred to `<name>.bin` in the user folder
     and the original deleted (session-17 writer semantics). Return
     ignored (next instr is cleanup free at `0x14078544f`).
   - `0x1407857d0` (per-component register loop): same shape —
     `0x1404c39b0` at `0x140785f43` builds `&rbp-0x60`, then
     `0x1401f0f90` at `0x140785f5a` (rcx=`[rdi+8]` mgr, rdx=rsi name
     from `0x1404c8b50` at `0x140785f1f` with edx=`[r13+4]`,
     r8=`&rbp-0x60`); return ignored. Followed by
     `0x1404c8eb0`/`0x1404c3c50` re-lookup/register
     (`0x140785f9f`/`0x140785fb5`).
   - **Read-back: yes.** Reader `0x1401f16f0` census is exactly 5
     sites: dispatcher `0x140554703`, `0x1405d9450`@`0x1405d9c31`,
     `0x1405dbe70`@`0x1405dc620`, `0x140783f30`@`0x14078487c`,
     `0x140787fb0`@`0x1407886f7`. The `0x140783f30` site (pdata
     3840 B, immediately preceding the spawn apply) uses the same
     name builder `0x1404c9060` (`0x140784866`, edx=`[r14+0xc4]`)
     and mgr+8 (`0x140784870`), then XML-parses the result
     (`0x140190570`/`0x140190790` at `0x14078494a`/`0x14078496d`) —
     the load twin of the spawn write. Writer census is exactly 5
     sites: dispatcher ×2, save-thread `0x1405f4c50`@`0x1405f53f6`,
     `0x140784e30`@`0x14078543f`, `0x1407857d0`@`0x140785f5a`.
     So the spawn sidecars are a persistent cache read back on
     vehicle load, not a transient handoff.
2. **Dispatcher `0x140554680` (9010 B) write sites audited
   (session-18 step 2 closed).** Head read: type==4 →
   `0x1401f16f0(rcx=arg2+8)` at `0x140554703`; type!=4 → path copy +
   replace-helper `0x14017bcd0` + `0x140182dd0` resolve + copy-out
   read `0x140183bc0` at `0x140554751` (`sete` on al==0). On success
   it builds the resolved full path (type 4: user base `0x1401f43e0`
   + concat at `0x1405547c9–0x140554902`; else VFS resolve at
   `0x1405547a3`), lists the sibling `bin` directory via
   `0x1401f0680` at `0x14055498d` (literal `"bin"` at
   `0x140b8596c`), walks entries calling `0x140317230`
   (`0x140554a6d`), then:
   - Site 1 `0x140554c96`: `0x1401f0f90(rcx=r12, rdx=&rbp+0x170,
     r8=&rbp+0xb8)` — data is the buffer loaded at function head;
     name built by `0x1404c9060` (`0x140554c7f`) from
     `[obj+0xc4]` of the object returned by `0x140556d90`
     (`0x140554c63`). This is the whole-vehicle sidecar.
   - Site 2 `0x140555354`: `0x1401f0f90(rcx=r12, rdx=rax-from-
     0x1404c8b50, r8=&rbp-0x70)` inside the per-component loop
     (`inc edi` at `0x1405553e9`); data is the component XML
     serialized by `0x14093c3b0` (`0x1405552e7`) or the substring
     copy (`0x140555337`); name from `0x1404c8b50`
     (`0x140555344`, edx=`[rbx+4]`).
   - **Safety verdict (session-18 step 2): NOT safe as written.**
     Both sites ignore the writer's return (no test after either
     call; site 1 falls into `movq $0,[rbp+0x148]`, site 2 into
     buffer-free cleanup), and the writer itself deletes the
     original unconditionally (session 17). A failed/short sidecar
     write therefore still removes the source. Also note the
     delete path inside the writer is always user-folder based
     (`0x1401f43e0` + base_name, session 17) regardless of the
     dispatcher's type branch — for type!=4 (VFS) loads the file
     deleted is the user-folder path of that name, while the
     `.bin` is written to the same user-folder namespace. Which
     asset types get sidecarred is thus: every successful dual-path
     load (whole vehicle at site 1) plus every component spawn
     (site 2), with no per-type gate beyond the initial read
     success (`test al; je` skip at `0x14055475e`).
3. **`0x1405d0b00` pipeline settled: spawn/entity dispatch wrapper,
   file endpoint is solely the dispatcher call.** Full-body slice
   (`s20_5d0b00_full.txt`, 4756 B): head copies descriptor fields
   from arg2 (rsi) into arg1 (rcx) — string at +0xd0/len+0xd8 →
   rcx+0x58 (`0x1405d0c11–0x1405d0c3f`), byte +0xe1 → rcx+0x1a8,
   sixteen floats +0x04…+0x40 float→double converted into a stack
   struct at `[rbp+0x90]` (`0x1405d0c5d–0x1405d0d6c`). Exactly one
   `0x140554680` call (`0x1405d1721`): name string built from
   `[rsi+0x130/+0x138]` (`0x1405d16a7–0x1405d16d1`), stack args are
   the saved `[rbp+0x230…]` holder set, result stored to
   `[rsp+0x78]`, then `[rax+0xc4]` → `[rdi+0x160]` guarded by
   `[r15+0x10]!=0` (`0x1405d172b–0x1405d1742`), followed by ring
   walks registering the loaded object. Its 4 E8 callers:
   `0x1405e8ad0`@`0x1405e94b6`, `0x1405e9820`@`0x1405ea469`,
   `0x140731380`@`0x140731be7`, `0x140732140`@`0x140732cbe`
   (census). Call-target list of the whole function contains no
   other file helper — all disk I/O goes through the dispatcher.
   This matches A's case-0xc spawn-dispatch reading (PROGRESS-A
   01:14); K adds only that the descriptor's name string at
   +0x130 is the file the dispatcher loads, so the descriptor is
   externally-authored (level/save) data reaching the dual-path
   reader. No K symbol line for `0x1405d0b00` (A-lane function).

### Proposed fixes (write-ups only — nothing applied, per GOAL.md)
1. **Gate the sidecar original-delete inside the writer**
   (sharpens sessions 17–18): in `0x1401f0f90`, skip the
   `DeleteFileW` at `0x1401f124f` when the `0x1401f1320` write
   result (`r13b`) is 0. This session proves both dispatcher sites
   (`0x140554c96`/`0x140555354`) and both spawn sites
   (`0x14078543f`/`0x140785f5a`) ignore the return, so the gate
   must live in the writer itself. Why: today a disk-full/AV-lock
   during vehicle/component sidecar writes deletes the only
   original while leaving a truncated `.bin` that the reader's
   MD5 check then rejects — falling back to a file that no longer
   exists. Risk: low (successful writes byte-identical).
2. Sessions 2–18 fixes stand unchanged.

### Exact next step for the following session
1. **Remaining reader pipelines:** name `0x1405d9450` /
   `0x1405dbe70` (reader sites `0x1405d9c31`/`0x1405dc620`) and
   `0x140787fb0` (site `0x1407886f7`) — spawn/script cluster;
   coordinate A/G before naming. K endpoint only: confirm each
   consumes the inflated buffer as vehicle XML (rapidxml parse
   sites already visible in `0x140783f30`).
2. **`0x140783f30` load-twin confirmation:** walk its tail to
   confirm it registers the loaded vehicle the same way
   `0x1407857d0` does (shared `0x1404c9060` name + `0x1404c8eb0`
   lookup), closing the spawn-write/load-read loop.
3. Slot42 family + `0x1401b19f0` one-step contexts: carried over,
   low priority.

### Symbols/types written this session
- `symbols/SYMBOLS-K.txt`: new entry for `0x140554680`
  (`load_file_dual_path_and_sidecar_vehicle_data`). Deliberately
  no lines for `0x140784e30`/`0x1407857d0`/`0x1405d0b00`
  (F/A-lane functions in CONFLICTS; K endpoints recorded in
  PROGRESS only).
- `types/TYPES-K.h`: session-19 block — dispatcher signature +
  dual-path/sidecar structure, spawn BranchB sidecar args,
  `0x1405d0b00` descriptor field notes (+0xd0 string, +0x130 name,
  +0xc4 id propagation).
- Scratch: `scratch/s20_*.txt` (full slices of `0x140784e30`,
  `0x1407857d0`, `0x140554680`, `0x1405d0b00`, head of
  `0x140783f30`).

## 2026-12-09 14:39 UTC — session 20 (remaining .bin readers named: 5d9450/5dbe70 twin vehicle-load builders, 787fb0 workbench spawn, 783f30 load-twin closed)

### What I looked at this session
- Executed all three session-19 next steps (1: name the remaining
  `0x1401f16f0` reader pipelines `0x1405d9450`/`0x1405dbe70`/
  `0x140787fb0`; 2: walk `0x140783f30` tail to confirm the load twin;
  3: slot42/`0x1401b19f0` carried over unchanged, low priority).
- Methods: fresh full-body objdump slices
  (`scratch/s21_5d9450_full.txt` 10772 B, `s21_5dbe70_full.txt`
  7056 B, `s21_787fb0_full.txt` 3536 B, `s21_783f30_full.txt`
  3837 B, `s21_5d8960_head.txt`, applier windows at
  `0x140857778`/`0x1408578b6`, helper heads `0x140911b90`/
  `0x140911a10`) plus python PE/.pdata censuses
  (`scratch/s21_census.py`: `bytes.find` E8/E9 rel32 scan with
  pdata attribution; RTTI COL/TD/literal reads). Binary sha256
  unchanged (`d854d69835917fc538e1a47216679729d26550ac96f94fead69109d8480c86e0`,
  rechecked). Overlap checked first: no K symbol existed for any
  of the four functions; I records `0x1405d9450`/`0x1405dbe70` only
  as `0x140549660` callers (PROGRESS-I session 39), J only as a
  bbox-sentinel negative (PROGRESS-J), F names the workbench
  applier callees at wire level but not these two spawn helpers,
  and A/F own `0x140855e20`/`0x14086a4c0` (endpoints only here).
  CONFLICTS.md: no K line for any of the four; the only K conflict
  remains `0x1401f16f0` (I `fs_read_bin_file` vs K
  `read_bin_sidecar_or_original` — K name stands, evidence in
  session 17). REJECTED.txt: only the pre-fixed `0x140852a58` K
  label and one B line; no new K rejections.

### Corrections to earlier sessions
- **Session-19's "reader census (5)" list was incomplete in one
  respect:** `0x1405d9450` and `0x1405dbe70` are not independent
  pipelines — they are the two successive per-vehicle builders of
  a single caller, `0x1405d8960`, which first writes the pending
  vehicle's typed XML and only then calls them (finding 1). The
  session-19 TYPES-K note listing them as separate reader sites
  is superseded by finding 1's single-pipeline description;
  addresses are unchanged.
- **Session-19 finding 1's spawn-pair framing refined:** the two
  `0x140783f30`/`0x140787fb0` readers are both applier callees in
  `0x140855e20` (subtypes `0x15`/`0x1c` by jump-table read this
  session), not generic spawn-route helpers (finding 2). F's
  wire identity for the workbench event vtable (`0x140b8fd68`,
  `c_network_message_server_to_client_use_workbench`, serialize
  `0x14023c390`, subtype 13) is corroborated here (COL
  `0x140bc2540`, TD `0x140cd75b0`, python-read).

### Concrete findings
1. **Remaining readers `0x1405d9450`/`0x1405dbe70` are twin
   per-vehicle builders of the single caller `0x1405d8960`
   (sole E8 site `0x14086b28b` in `0x14086a4c0`).** Census
   (this session): `0x1405d9450` has exactly 1 E8 site
   (`0x1405d8ef7`); `0x1405dbe70` exactly 2, both in
   `0x1405d8960` (`0x1405d8f48`, `0x1405d924e`).
   - Caller head (`s21_5d8960_head.txt`): copies ~20 stack args
     into a locals block, loops the vehicle ring at
     `[ctx+0x320]` (count `+0x330`, type-slot filter
     `[entry+0x10]!=5` skip at `0x1405d8ac0`), and for each
     vehicle with `[entry+0xe0]!=0` and flags byte+1==0 /
     byte+0xd4==0 writes a typed XML file under the user folder
     via `0x1404c3b00` → `0x1401f1320` (text `"w"`, flag=0) at
     `0x1405d8c4a`, or via `0x1401f37a0` at `0x1405d8cb5` in the
     other flag branch. Return of the `0x1401f1320` write is
     unchecked (no test after `0x1405d8c4a`).
   - Builder `0x1405d9450` (10772 B): spatial pre-filter
     (ring walk at `r8`+0x20/+0x28/+0x2c, distance compare
     `comiss` at `0x1405d9be1`, flag byte+0xd5 gate), then the
     `.bin` read: name via `0x1404c8b50` (edx=`[r12+4]`,
     `0x1405d9c15`) → temp, `0x1401f16f0(mgr=[rbp+0xe8]+8,
     &name, &out)` at `0x1405d9c31`, `test bl,bl; je 0x1405da596`
     on failure. On success it re-compresses the inflated bytes
     via `0x14021ce40` at `0x1405d9cb3`, then — gated on
     singleton byte `[0x140296940()+0x108]!=0` (`0x1405d9cc4`) —
     lists the sibling `"bin"` dir (`"bin"` literal
     `0x140b8596c`, python-verified) via `0x1401f0680` at
     `0x1405d9df8`, reads each entry with `0x1401f1900`
     flag=1 (full path, text `"r"`) at `0x1405d9ec9`, MD5-hashes
     via `0x140188f40` at `0x1405d9f71` + `0x140317310` at
     `0x1405d9f82`, serialises the list via `0x140911a10` at
     `0x1405da06e`, deflates via `0x14017d880` at `0x1405da0fa`,
     builds a load task via `0x1405499b0` at `0x1405da326`
     (+ `0x14058c2e0` at `0x1405da340`), and enqueues it via
     `0x140549660` at `0x1405da3d5` (A/F's
     `network_outgoing_enqueue_vehicle_load_task`). The
     `0x140549660` result is ignored; the entry state is set to
     2 and byte+0xd4 cleared after the call
     (`0x1405da3da`/`0x1405da3e2`).
   - Builder `0x1405dbe70` (7056 B) is the second builder in
     the same caller: identical read shape (name
     `0x1404c8b50` edx=`[r13+4]` at `0x1405dc60a`,
     `0x1401f16f0(rcx=lea [r12+8])` at `0x1405dc620`,
     `test bl,bl; je 0x1405dceb1`), recompress
     `0x14021ce40` at `0x1405dc6a6`, same singleton+0x108 gate,
     same `"bin"` listing (`0x1401f0680` at `0x1405dc7ec`),
     `0x1401f1900` flag=1 at `0x1405dc8ce`, MD5
     `0x140188f40`/`0x140317310` at `0x1405dc96e`/`0x1405dc97f`,
     `0x140911a10` at `0x1405dca80`, deflate `0x14017d880` at
     `0x1405dcb0d`, task `0x1405499b0` at `0x1405dcd30`,
     enqueue `0x140549660` at `0x1405dcde6`. Pre-read spatial
     filter differs: `0x140185020` bbox-resolve at
     `0x1405dc56d` with six `comisd ja 0x1405dcec8` rejects
     (`0x1405dc580–0x1405dc5e3`).
   - The caller runs `0x1405d9450` **only when the typed-XML
     block produced no output**: after the call it compares the
     three out-ring counts (`[rsp+0x60]`, `[rsp+0x78]`,
     `[rbp-0x70]`) against 0 and jumps to `0x1405d9255` if all
     zero (`0x1405d8efc–0x1405d8f0b`); `0x1405dbe70` runs only
     otherwise (`0x1405d8f48`, with a second site at
     `0x1405d924e` in the tail loop). So the two builders are
     primary/alternate load paths for the same vehicle, not
     separate vehicle classes. Neither builder XML-parses the
     inflated buffer — the bytes go to the load-task enqueue.
2. **Reader `0x140787fb0` (3536 B) is the workbench spawn
   applier; sole caller is `0x140855e20` subtype `0x1c`.**
   Census: exactly 1 E8 site (`0x1408578e9`); jump table at
   `0x14085e75c`: entry 27 → subtype `0x1c` (python table
   read). Call args at `0x1408578e9`: rcx=`[0x140ce190]+0x38`
   (session ctx), rdx=r14 (envelope), r8=rdi (peer/event),
   r9d=movzwl `[r13+0x10]` (peer id), stack
   `[rsp+0x20]`=session+0xce600, `[rsp+0x28]`=peer id u16,
   `[rsp+0x30]`=rsi.
   - Head: grid lookup over the ring at arg3+0x1c0 (id match
     `[entry+0x80]==u16 [rbp+0xe8]` at `0x1407880d3`), then
     per-element loop calling `0x140769590` at `0x14078869d`
     and `0x140783900` at `0x140788683`.
   - `.bin` read: whole-vehicle name via `0x1404c9060`
     (edx=`[r14+0xc4]`, `0x1407886de`) → temp,
     `0x1401f16f0(mgr=[rbp+0xc8]+8)` at `0x1407886f7`
     (operands `mov 0xc8(%rbp),%rcx; add $8,%rcx` at
     `0x1407886e4–eb`), `test bl,bl; je 0x140788d3d` on
     failure (cleanup, no register).
   - On success: copies inflated bytes to a fresh aligned
     buffer (`0x1409b6adc` at `0x14078873f`), builds a 0x408
     object via `0x1404be240` (rcx=alloc, rdx=`lea [r14+0x40]`
     at `0x140788790`), document alloc 0x4a0 + `0x140190570`
     at `0x1407887dc`, parse via `0x140190790` at
     `0x140788802` (mode-0 branch; mode-1 branch is the
     `dec ebx`/substring-copy idiom at `0x14078880e–0x14078885c`,
     same shape as `0x140783f30` below), then
     `0x140911b90` find-or-create `"vehicle"` (literal
     `0x140b858f8` verified `"vehicle"`) at `0x140788885`
     (r9=`0x140b858f8`, rdx=`lea 0x0(%rbp)` ctx struct,
     stack `[rsp+0x20]`=r15 object). Second
     `0x140911b90` on the serialised output at
     `0x140788970`, then `0x1401f6ed0` at `0x14078897e`,
     compress `0x14021ce40` at `0x140788993`.
   - Registration tail: scans the ring at
     `[rsi+0xf8]` (cap `+0x100`, count `+0x108`) for
     `[entry+0x26c]==2` + id `[entry+0x248]==[rcx+0x118]` +
     memcmp `[entry+0x240]` vs `[rcx+0x110]`
     (`0x1407889d4–0x140788a08`), computes a spawn transform
     (double math `0x140788a10–0x140788aa9`), then per matching
     entry pushes a 0x48 record (vtable `0x140b8fd68` verified
     as `c_network_message_server_to_client_use_workbench`,
     dword+8=`0xd`, u16+0x10=key, doubles at +0x18/+0x20/+0x28,
     int+0x30) into the ring at `[entry+0xf0]`
     (`0x140788b47–0x140788c01`) and calls
     `0x14022d780` at `0x140788c2c`. K endpoint: the inflated
     bytes are consumed as vehicle XML (rapidxml
     `0x140190570`/`0x140190790`) — confirmed.
3. **`0x140783f30` load-twin confirmed (session-19 step 2
   closed): tail registers the loaded vehicle the same way
   `0x1407857d0` does.** Full-body slice `s21_783f30_full.txt`
   (3837 B; sole E8 site `0x1408577ab` in `0x140855e20`,
   subtype `0x15` by jump-table entry 20 → `0x140857778` block).
   - Head: tile/grid resolve (ring walk at r8+0x1c0, id
     `[entry+0x80]==bx` at `0x140783fcb`), transform math
     (consts `0x140bb4260`/`0x140bb4580`/`0x140bb4938`, rounding
     via `0x1409d9728` at `0x14078400f`/`0x140784042`).
   - Per-element loop (`0x1407846e0`): `0x140769590` at
     `0x14078483e`, `0x140783900(r15, r13, [rsi+0xe8]->+0x8)`
     at `0x14078481e` — the same register-call pair as
     `0x140787fb0` (`0x140788683`/`0x14078869d`).
   - `.bin` read: whole-vehicle regenerate —
     `0x1404c9060` (edx=`[r14+0xc4]`) at `0x140784866` →
     `0x1401f16f0(mgr=[rbp-0x50]+8)` at `0x14078487c`,
     `test bl,bl; je 0x140784cad` on failure (the tail
     `0x140784cad` path: recompress + register-or-skip).
   - Parse: aligned copy (`0x1409b6adc` at `0x1407848b5`),
     0x408 object via `0x1404be240` (rdx=`lea [r14+0x40]`) at
     `0x140784910`, doc 0x4a0 + `0x140190570` at
     `0x14078494a`, parse `0x140190790` at `0x14078496d`
     (mode-0; mode-1 substring idiom `dec ebx` at
     `0x140784979`), `0x140911b90` `"vehicle"` at
     `0x1407849e8`, serialize buffer (0xf00000 halving alloc
     loop at `0x140784a09–0x140784a78`, 0x18 wrapper at
     `0x140784a7d`), second `0x140911b90` at `0x140784ae3`,
     `0x1401f6ed0` at `0x140784af1`.
   - Registration tail (the twin check): gated branch
     `cmp $1,%ebx; ja 0x140784cad` at `0x140784ba8` +
     `[r14+8]` validity via `0x1404c8710` at `0x140784bc3`
     (`test al; jne` skip), per-ring-element
     `0x1404aa960` at `0x140784bf5`, then spawn registration:
     `0x140522b40` at `0x140784c23`
     (rcx=`[r15]+0x62c0`, r8=`[r15]+0xbb670`, rdx=`[r14+8]`,
     r9d=`[rax+0x178]`), `0x1404c8120` at `0x140784c41`
     (rcx=`[r14+8]`, rdx=`[r15]+0x64d0`, r8=`[r15]+0xbb670`,
     r9=`lea -0x40(%rbp)`), `0x140783900` at `0x140784c56`,
     `0x1405d48b0` at `0x140784c70`
     (rcx=`[r15]+0x188`). Then the vehicle-index tail
     (ring at `[r9+0x30]`, id match `[rdx+4]==r11d` sets
     byte+0=1 at `0x140784ca8`), a final `0x14021ce40`
     compress at `0x140784cc2`, and the per-entry notify loop
     (`0x14023dae0` at `0x140784d59` for entries with
     `[entry+0x80]==key`, `0x14022d250` queue at
     `0x140784d2b` when byte+0xa0==0). Registration shape
     matches `0x1407857d0`'s register tail (`0x1404c8eb0`
     relookup + `0x1404c3c50` at `0x140785f9f`/`0x140785fb5`,
     session 19) in the shared helpers
     (`0x140783900`, `0x140769590`, `0x140522b40`,
     `0x1405d48b0` all appear in both functions) — the spawn
     write (`0x1401f0f90`) / load read (`0x1401f16f0`) loop is
     closed on both ends.

### Proposed fixes (write-ups only — nothing applied, per GOAL.md)
1. **Check the typed-XML write in caller `0x1405d8960`**
   (`0x1401f1320` at `0x1405d8c4a`, return unchecked): the
   null-output fallback to builder `0x1405d9450` at
   `0x1405d8efc–0x1405d8f0b` only fires when the three out-ring
   counts are all zero, so a failed/short write with a stale
   count silently skips the alternate load path. Proposed:
   test the `0x1401f1320` return and treat 0 as "no output"
   (fall through to `0x1405d9450`) and log the path. Risk:
   low — successful writes are byte-identical. Complements
   session-12 fix 1 (`fwrite` checks in the writers
   themselves); this is the caller-side half for this site.
2. **Log `0x1401f16f0` read failures at the two spawn readers**
   (`test bl,bl; je` at `0x1407848a0` → `0x140784cad` and
   `0x14078871c–71e` → `0x140788d3d`): both silently recompress/
   register whatever was already in the locals. Proposed:
   log the whole-vehicle name (`0x1404c9060` result) on the
   failure branch at both sites so a missing/corrupt sidecar
   is diagnosable, pairing with session-9 fix 2 (log mesh
   failures) and session-5 fix 2 (log dropped sender files).
   Risk: none (log-only).
3. Sessions 2–19 fixes stand unchanged.

### Exact next step for the following session
1. **Applier subtype identities for the two readers:**
   confirm the wire names for subtypes `0x15`/`0x1c` in
   `0x140855e20` against A/F's factory map (K verified only the
   jump-table entries 20/27 → blocks `0x140857778`/
   `0x1408578b6` and the `0x140b8fd68` workbench vtable).
   Coordinate A/F before naming the two `0x140783f30`/
   `0x140787fb0` symbols beyond the K-side
   `read_bin_sidecar_and_parse_vehicle_xml` shape.
2. **`0x1405d8960` tail loop:** the second `0x1405dbe70` site
   at `0x1405d924e` and the `0x1405dda10` call at
   `0x1405d91f9` — confirm the fallback ordering when both
   builders produce output (duplicate task enqueue risk via
   `0x140549660` dedup state at `+0x10`). K endpoint only;
   A/F own the enqueue semantics.
3. Slot42 family (`0x1401c37b0` slots +0x150/0x158/+0x160/
   +0x178) + `0x1401b19f0` one-step contexts: carried over,
   low priority.

### Symbols/types written this session
- `symbols/SYMBOLS-K.txt`: new entries for `0x1405d9450`
  (`build_vehicle_load_task_from_bin_sidecar_primary`),
  `0x1405dbe70`
  (`build_vehicle_load_task_from_bin_sidecar_alternate`),
  `0x1405d8960` (`write_pending_vehicle_xml_and_build_load_tasks`),
  `0x140787fb0` (`apply_workbench_spawn_request_reading_bin_sidecar`),
  `0x140783f30` (`apply_spawn_request_reading_bin_sidecar`).
  Descriptors-name shapes only for the two applier callees
  (step 1 caveat recorded in PROGRESS).
- `types/TYPES-K.h`: session-20 block — the five-function
  `.bin` reader pipeline (caller → twin builders → enqueue;
  applier subtypes `0x15`/`0x1c` → spawn readers → register),
  shared register-helper set, singleton+0x108 gate note.
- Scratch: `scratch/s21_*.txt`, `scratch/s21_census.py`.

## 2026-12-09 14:41 UTC — session 21 (applier wire subtypes 0x15/0x1c pinned, duplicate-enqueue guard proven, menu slot+0x10 dispatch negative, blend trigger proven reachable)

### What I looked at this session
- Executed all three session-20 next steps (1: applier subtype wire
  names for `0x140783f30`/`0x140787fb0`; 2: `0x1405d8960` tail-loop
  fallback ordering / duplicate-enqueue risk; 3: slot42 + `0x1401b19f0`
  carried over unchanged) plus session-15 step 1 (menu slot+0x10
  callers) and step 2 (blend trigger frequency).
- Methods: python PE/jump-table/registry reads
  (`scratch/s22_*.txt`, `s22_5d8960_tail.txt`, `s22_857778_8578b6.txt`,
  `s22_824490_blend.txt`, `s22_840b50_blend.txt`, `s22_tick.txt`,
  `s22_549660.txt`) + CSV read of `worker-F/registry_names.csv` +
  objdump slices of the applier blocks, the `0x1405d8960` tail,
  `0x140549660` head, `0x1405dda10` head, all 12 inner forwarder
  stubs (`0x140b18980` vtable), and both blend caller windows.
  Cross-checked the shipped asset
  `game/rom/graphics/placeholder_file.txtr` header field by field.
  Binary sha256 unchanged
  (`d854d69835917fc538e1a47216679729d26550ac96f94fead69109d8480c86e0`,
  rechecked). Overlap: F owns the seg1 wire map and the
  `0x140855e20` gate analysis (wire identities adopted below, not
  re-derived beyond the two case blocks); A/F own the enqueue
  semantics of `0x140549660` (K endpoint only); C owns the menu
  vtable/tick mapping (slot+0x10 negative recorded as K endpoint).

### Corrections to earlier sessions
- **Session-20's wire-name caution is now resolved, and its two
  K-side function names had the wire identities swapped.**
  Applier subtype `0x15` → block `0x140857778` → `0x140783f30`;
  subtype `0x1c` → block `0x1408578b6` → `0x140787fb0`
  (finding 1). So `0x140783f30` is the `use_workbench` applier
  callee and `0x140787fb0` is the `edit_vehicle` applier callee —
  the reverse of session-20's `apply_workbench_spawn...`
  (787fb0) / `apply_spawn...` (783f30) labels. Bodies, `.bin`
  endpoints and register tails from session 20 are unaffected;
  corrected SYMBOLS-K lines appended this session (last-wins).
- **Session-15 finding 2 ("blend trigger not proven") is now
  proven reachable** (finding 4): the placeholder-desc branch
  gates are fully traced, and the `0x140840b50` blend site has
  no 512 gate at all. Session-15 proposed fix 1 stands, now
  with the trigger proven rather than candidate.

### Concrete findings
1. **Applier wire subtypes pinned (session-20 step 1 closed).**
   Jump table `0x14085e75c` read by python this session: entry 20
   → `0x140857778` (subtype `0x15`), entry 27 → `0x1408578b6`
   (subtype `0x1c`). Both blocks have byte-identical preambles
   (objdump `s22_857778_8578b6.txt`): `lea 0xce600(%r15),%rdx`,
   `lea 0xce5d0(%r15),%r9`, `rcx=[r15+0xce190]+0x38`, stack args
   `[rsp+0x20]`=session+0xce600, `[rsp+0x28]`=u16 peer id
   (`movzwl [r13+0x10]`), `[rsp+0x30]`=rsi, `rdx=r14` (envelope),
   `r8=rdi` (peer/event); calls `0x140783f30` at `0x1408577ab`
   and `0x140787fb0` at `0x1408578e9` respectively, each ending
   `jmp 0x14085d772` (common exit). Neighbours confirm the
   neighbourhood: entry 21 (subtype `0x16`) → `0x1408577b5` →
   `0x140788d90`; entry 26 (`0x1b`) → `0x140857891` →
   `0x140787540` — distinct callees, consistent with registry
   neighbours `use_wardrobe`/`get_vehicle_data`.
   Registry (`worker-F/registry_names.csv`, F's seg1
   ordinal==wire rule, independently spot-confirmed this
   session): seg1 idx21 = `use_workbench` (seq 39,
   `0x1402383b3`), idx28 = `edit_vehicle` (seq 46,
   `0x14023852d`). Therefore subtype `0x15` = `use_workbench`
   (c2s request) drives `0x140783f30`, and subtype `0x1c` =
   `edit_vehicle` drives `0x140787fb0`. Caution carried from F:
   seg0 seq names do NOT match wire subtypes for the tail
   (seg0 `0xd`/`12`…), so the s2c notifications
   (`use_workbench` seg0 `0x10`/wire `0xd`, vtable
   `0x140b8fd68` pushed by `0x140787fb0`'s register tail) must
   not be confused with these c2s request subtypes. K endpoint
   only: both callees read the whole-vehicle `.bin` sidecar,
   parse it as vehicle XML and register the spawn (session 20,
   unchanged).
2. **`0x1405d8960` tail: duplicate enqueue impossible; duplicate
   construction still possible (session-20 step 2 closed).**
   Full tail slice `s22_5d8960_tail.txt`
   (`0x1405d8e80–0x1405d944f`):
   - Primary `0x1405d9450` call at `0x1405d8ef7` with the three
     out-rings (rsp+0x50, rsp+0x68, rbp−0x80) zeroed just before
     (`0x1405d8e97–0x1405d8eb6`). After return, all-three-zero
     (`cmp %edi` at `0x1405d8efc`/`0x1405d8f02`/`0x1405d8f08`)
     → `je 0x1405d9255` (skip everything). Otherwise alternate
     `0x1405dbe70` at `0x1405d8f48` — rings NOT re-zeroed, so it
     appends after the primary's output.
   - The three rings are then drained into r14 rings
     (`0x1405d8f70` → r14+0x28, `0x1405d9050` → r14+0x40,
     `0x1405d9130` → r14+0x58): each loop pops a pointer,
     pushes it, decrements the source count slot to 0. Then
     `0x1405dda10` ×3 (`0x1405d91f9`/`0x1405d9209`/`0x1405d9219`)
     on the three r14 rings — head verified: div-index walk,
     `comisd` AABB pair compares (+0x80/+0x98, +0x88/+0xa0,
     +0x90/+0xa8), `[elem+0x60]>0` branch — a pairwise
     bbox-overlap test. No file I/O.
   - Second `0x1405dbe70` call at `0x1405d924e` (tail, after the
     overlap trio): the three source rings' counts are all 0
     by then (drained in the step above), so it receives fresh
     empty rings. Enqueue dedup: `0x140549660` head verified
     (`s22_549660.txt`): scans the ring at rcx+0x320
     (items+0x320/cap+0x328/head+0x32c/count+0x330) for
     `[entry+4]==target id`; if found and `[entry+0x10]!=1`
     (`cmpl $1,0x10(%rbx)` at `0x1405496d0`) → return without
     enqueueing (`jne 0x140549984`); if `==1` → set to 2
     (`movl $2,0x10(%rbx)` at `0x1405496da`) and proceed. The
     `+0x10` 1→2 latch is the once-only guard. Builders also
     set their own entry `[entry+0xc]=2` after enqueue
     (`0x1405da3e2` in `0x1405d9450`, `0x1405dcdeb` in
     `0x1405dbe70`), but the latch in `0x140549660` is the
     authoritative guard: primary and alternate share the same
     per-vehicle entry, so whichever enqueues first flips the
     latch and the other's enqueue call no-ops. Residual waste
     (bounded, not a correctness bug): task *construction*
     (`0x1405499b0` + `0x14058c2e0`) runs before the enqueue
     call in both builders with no pre-check of the latch, so
     a duplicate path builds (and discards) a task object.
3. **Menu slot+0x10 (`0x14083a7b0`) has no identified dispatch
   (session-15 step 1 negative).** Menu vtable `0x140b4da60`
   dumped this session: slot+0x10 = `0x14083a7b0`, slot+0x18 =
   `0x14083e2a0`, slot+0x20/+0x30 = `0x14083e3c0`, slot+0x28 =
   `0x14083e420`, slot+0xb0 = `0x140840b50` (24 slots; beyond
   +0xb0 is the `"meshes/survivor_female_western.anim"` string,
   not code). Inner vtable `0x140b18980` dumped; all 12
   forwarder stubs objdump-verified this session: inner slot N
   forwards to state slot N+0x40 for N=1..12 (inner+0x08→state
   +0x48 via `0x14089cb10`, inner+0x10 `0x14089cad0`→state
   +0x50 `jmp *0x50(%rax)` at `0x14089caf2`, …, inner+0x60
   `0x14089c730`→state +0xa0). Inner slot0 (`0x14089cbc0`)
   is the transition body, not a plain forwarder. There is
   **no inner slot mapping to state slot+0x10** (it would
   require inner slot −0x30). The tick body's five
   `call *0x10(%rax)` sites (`0x1408e0a21`/`0x1408e0a9c`/
   `0x1408e0c76`/`0x1408e0d7c`/`0x1408e0e84`, FF5010 grep of
   `s22_tick.txt`) all dispatch on `rcx=r14` (the outer
   `c_application`, slot+0x10 = `0x1401be690` gamepad poll per
   C) — verified at sel4 head (`0x1408e0a12–21`) and sel2 head
   (`0x1408e0c67–76`): `mov (%r14),%rax; mov %r14,%rcx;
   call *0x10(%rax)`. The queue drainer `0x1409495c0`
   dispatches to inner slots (Q3→inner+0x10→state+0x50 =
   `0x140840850` UI-root forwarder, not menu slot+0x10).
   Conclusion (bounded): menu virtual_16 is reachable by none
   of the identified dispatch forms (E8 census = 0, no inner
   forwarder, tick slot+0x10 calls are on the outer object).
   K consequence for the session-14/15 caveat: slot10 cannot
   queue deferred mesh events in the identified flows because
   slot10 itself never runs; the owner-ring events that do
   exist are queued by ctor/slot+0x18 paths and drained by
   slot+0x18/slot+0x20 before the dtor on transition paths
   (session 15). The inner-dtor/staging-replacement loss
   window remains theoretical only. Caveat: a computed
   function-pointer dispatch not matching these forms is not
   excluded by these censuses.
4. **Blend OOB trigger proven reachable (session-15 step 2
   closed).** In `0x140824490` (`s22_824490_blend.txt`):
   memcmp at `0x140825847` (`[r12+0xf8]` name vs temp) sets
   `bl`: names equal → `bl=0` (`xor %bl,%bl` at `0x14082585e`);
   else `bl=dil` (1). `test %bl,%bl; je 0x140825c13` at
   `0x140825884–886`: equal-names branch jumps to
   `0x140825c13`, where desc dims come from the object at
   `[-0x78(%rbp)]` (+0x60/+0x64 at `0x140825c17/1b`). The
   not-equal branch falls through to the sub-branch: read via
   `0x1401f2e60` at `0x1408259bb`; only if it succeeds AND
   `[rbp+0x90]==0x200` AND `[rbp+0xb0]==0x200`
   (`0x1408259c4`/`0x1408259d0`) is `bl=1`
   (`mov $1,%bl` at `0x1408259dc`); else `bl=0`
   (`0x1408259e4`). `test %bl,%bl; je 0x140825a9f` at
   `0x140825a10`: `bl!=0` → 512² fmt2 desc
   (`0x1401b2530`/`0x1401ad4a0` at `0x140825a6f`/`0x140825a98`);
   `bl==0` → placeholder branch (`0x140825a9f`): texture from
   `"graphics/placeholder_file.txtr"` (`0x140b19be8` lea at
   `0x140825ac9`), slot1 `call *0x8(%rax)` at `0x140825b0e`,
   desc dims from tex+0x60/+0x64 (`0x140825b11/15`). Shipped
   file verified this session: 21,925 B, TXTR v3, fmt3, sel 0,
   packed u16 w=128 @13, h=128 @15, levels=8 @17 (serializer
   `0x140193490` reads packed u32/u8/u16/u16 — contrast
   session-15's aligned reading, corrected here: the file
   bytes at +14/+16 are the high halves, w/h are at +13/+15).
   The 128² desc then goes through const-fill + GL upload and
   into blend `0x1406038a0` at `0x140825d09`. So the OOB fires
   whenever the not-equal-names flag is set AND (the `0x1401f2e60`
   read fails OR its dims ≠512²) — i.e. whenever no valid 512²
   screenshot exists for that workshop item. The `0x140840b50`
   site (`s22_840b50_blend.txt`) has no gate at all: desc at
   `rbp+0x398` gets fmt3 imm (`0x140845927`) and w/h from a
   texture node after `call *%r8` slot1 (`0x140845918`,
   dims `0x14084591b/921`), then blend at `0x140845a0b`. The
   blend's own local desc is always 512² (`mov $0x200,%r9d` at
   `0x140603c93`, verified this session); the destination
   (caller desc) is the OOB side — get reads OOB, set writes
   OOB. Only the `0x1407fdf70` caller gates (session 15).

### Proposed fixes (write-ups only — nothing applied, per GOAL.md)
1. **Clamp the `0x1406038a0` blend loop to the caller desc size**
   (session-15 fix 1, now with trigger proven): iterate
   `min(512,desc_w)` × `min(512,desc_h)` or skip the blend when
   the caller desc is not 512². This session adds: the
   `0x140840b50` caller (`0x140845a0b`) has no upstream gate, so
   the fix must live in the blend itself (or in get/set bounds
   checks), not at callers. Why: the placeholder branch is the
   common missing-screenshot path, so this fires on ordinary
   workshop browsing, not an edge case. Risk: low (512² callers
   byte-identical).
2. **Skip task construction when the enqueue latch is already
   flipped** (minor perf nit from finding 2): test
   `[entry+0x10]!=1` in builders `0x1405d9450`/`0x1405dbe70`
   before `0x1405499b0`, mirroring `0x140549660`'s guard.
   Saves a task alloc+init per duplicate-path vehicle. Risk:
   none (enqueue already no-ops).
3. Sessions 2–20 fixes stand unchanged (session-15 fix 1 is
   restated as fix 1 above; session-20 fix 2's log-read-failures
   at the spawn readers stands).

### Exact next step for the following session
1. **Slot42 family** (`0x1401c37b0` slots +0x150/+0x158/+0x160/
   +0x178): shapes closed unless a result consumer is named
   upstream — low priority, optional.
2. **`0x1401b19f0` one-step caller contexts:** the only
   unbudgeted-drain exception remaining (coordinate C/H).
3. **Branch-2 blend desc provenance** (`0x140825c13` object at
   `[-0x78(%rbp)]`): which texture/object feeds it, and are
   its dims always 512? Only if cheap; the fix in (1) covers
   it regardless.
4. **`0x1401f2e60`** (read at `0x1408259bb`): small helper —
   identify mode/return convention if blend-gate work proceeds.

### Symbols/types written this session
- `symbols/SYMBOLS-K.txt`: correction lines for `0x140783f30`
  (→ `apply_c2s_use_workbench_request_reading_bin_sidecar`,
  wire subtype 0x15) and `0x140787fb0`
  (→ `apply_c2s_edit_vehicle_request_reading_bin_sidecar`,
  wire subtype 0x1c); new entry for `0x1405dda10`
  (pairwise bbox-overlap test over pointer rings, endpoint).
- `types/TYPES-K.h`: session-21 block — applier wire map
  (0x15/0x1c → callees, seg1 rule + seg0 caution), enqueue
  latch state machine (`+0x10`: 1→2 in `0x140549660`),
  menu slot+0x10 dispatch negative + inner forwarder map,
  blend trigger gates.
- Scratch: `scratch/s22_*.txt` (applier blocks, tail loop,
  enqueue head, tick slice, blend windows, menu/inner vtables).

## 2026-12-09 14:43 UTC — session 22 (1f2e60 flipping image loader, branch-2 blend texture = 512x512 shipped, slot+0xc0 gate = const-true stub, 1b19f0 contexts closed)

### What I looked at this session
- Executed session-21 next steps 3 (`0x1401f2e60` mode/return),
  2 (`0x1401b19f0` one-step caller contexts) and 4 (transition
  slot+0xc0 `0x1401413b0`), plus session-21 step 3/15-step-2
  remainder (branch-2 blend desc provenance: object at
  `[-0x78(%rbp)]` in `0x140824490`). Step 1 (slot42) carried over.
- Methods: full-body objdump (`scratch/s23_1f2e60.txt`
  `0x1401f2e60` to its ret, `s23_1710d0.txt` `0x1401710d0`,
  `s23_824490_head.txt` head of `0x140824490`, `s23_6038a0.txt`),
  python PE/literal reads, shipped-asset header reads
  (`rom/graphics/ui/mission_thumbnail_d.txtr`,
  `rom/graphics/placeholder_file.txtr`), E8 rel32 censuses.
  Binary sha256 unchanged (`d854d698…c86e0`, rechecked). Overlap:
  session 21 already proved the blend trigger reachable (its
  finding 4); this session closes the helper behind the
  `bl!=0` 512-source gate and the branch-2 desc's texture.
  C/H own transition slot+0xc0 semantics — K records only the
  gate endpoint (finding 3). REJECTED.txt: only the pre-fixed K
  line; CONFLICTS.md K lines re-checked (VFS/file helpers,
  `0x140554680`, spawn pair) — K names stand on evidence, no
  SYMBOLS-K change made for conflicts this session.

### Corrections to earlier sessions
- **Branch-2 blend desc IS always 512x512 in the shipped build**
  (session-15/21 "dims unproven" closed for branch 2; finding 2):
  the texture feeding `0x140824490` branch 2 is the shipped
  `mission_thumbnail_d.txtr` (fmt2, 512x512, 1 level), so that
  branch cannot take the blend OOB. The session-21 fix-1
  recommendation (clamp inside the blend) stands unchanged —
  it is now needed only for the placeholder branch
  (`0x140825a9f`, 128x128) and the ungated `0x140840b50` site
  (`0x140845a0b`, dims = whatever texture is live there).
- **TXTR scalar layout corrected:** w/h are packed u16 at file
  +13/+15 (session 21 already noted this for the placeholder;
  re-confirmed here for both shipped files), not the aligned
  offsets session 8/B read. No behavioural change (the loader's
  own serializer `0x140193490` reads packed fields).
- Session-21 step-3 item ("which texture/object feeds branch
  2, are its dims always 512?") is answered by finding 2 —
  the object's identity in registers is the get-or-create
  texture node, and its shipped source file is 512x512.

### Concrete findings
1. **`0x1401f2e60` (741 B, 10 E8 sites) is a flipping RGBA image
   loader: resolve by type, read whole file as text, decode the
   inner stream via `0x1401710d0`, then vertically flip pixels
   in place.** Signature `(mgr rcx→rdi, path rdx→r15,
   out_buf r8→rsi {buf+0, len u32+8}, out_w r9→r12,
   out_h stack→r13)`; returns `al` (1 = success). Census:
   exactly 10 E8 sites (`0x1402477ba`, `0x140252dad`,
   `0x140603c2e` inside blend `0x1406038a0` itself,
   `0x1407c5466`, `0x1407c964c`, `0x14080188a`, `0x1408021c5`,
   `0x1408259bb`, `0x14082aa21`, `0x1408457bd`).
   - Mount-wait gate (lock `0x14095e8d0`, spin on condvar
     mgr+0x50 while `[mgr+0x9c]!=[mgr+0x98]`), then gen++
     broadcast on exit — identical protocol to sessions 2/12.
   - Type resolution: stack type dword `[rbp+0x7f]`→ebx;
     type==4 → user base `0x1401f43e0` + converted rel path
     (`0x1401f2fc4`); else VFS `0x140182dd0(ecx=bl, …)` at
     `0x1401f2f52`, narrow result converted to wide
     (`0x14017b5c0` at `0x1401f2f60`) into the same wide temp.
   - Decode: strlen scan of the wide path, `0x1408edbb0`
     (wide→std::string), then `0x1401710d0(&out_desc_stdstring,
     &rsp+0x34 /*w*/, &rsp+0x38 /*h*/, &rsp+0x60 /*path*/)`
     at `0x1401f30ba` — **sole caller of `0x1401710d0`
     binary-wide**. `0x1401710d0` (538 B head read): builds a
     `std::ifstream`-shaped stream from the path
     (`0x140170c10` then `0x1401708e0` open; failure state at
     `[rsp+0xf0]` = 6/8 → error path via the iostream vtable
     pair at `0x140ae79b0`/`0x140ae7980`, literal
     `"iostream stream error"`), reads w/h (`(r15)`/`(r14)`
     dwords via `0x14016c6c0`), returns the stream's eax
     error code (`ebx` → caller `test eax; jne fail` at
     `0x1401f30cb–d1`). Format name (PNG/TGA/other) not
     claimed — error-code + w/h shape only.
   - Pixel buffer: `ebx = w·h·4` (`imul`/`shl $2` at
     `0x1401f30e3–e7`); if `ebx != [out+8]` free old buf,
     aligned-alloc 0x10 of `ebx` into `out`, store len; then
     `memcpy(out, stream_buf, ebx)` at `0x1401f3125`.
   - **Vertical flip**: `shr ebx` (pixel count = bytes/4),
     per-pixel loop (`0x1401f3140`): src index `r8d = off>>2`,
     `div r14d` (w) → row = quotient, col = remainder edx;
     dst index `r9d = (h−1−row)·w + col` (`sub`/`dec`/`imul`
     at `0x1401f3152–5c`); swap the two u32s (`mov` at
     `0x1401f316a–72`). Note: no bounds check on w/h —
     `div %r14d` at `0x1401f314c` divides by w; w==0 (decode
     failure with eax==0) would #DE. In practice the decode
     error path (`al=0`) is taken first on failure, so this
     needs a corrupt-but-"successful" decode to reach.
   - On success stores w→`*r12`, h→`*r13` (`0x1401f317d/181`),
     `bl=1`; always frees the stream buffer, destroys the
     wide temp, gen++ broadcast, returns al=bl.
   - Caller contract at the blend gate (`0x1408259bb`):
     `test al; je` fail, then `cmp 0x200,[rbp+0x90]` and
     `cmp 0x200,[rbp+0xb0]` (the out w/h slots — r9=&rbp+0x90,
     stack=&rbp+0xb0) → `bl=1` only for an exact 512x512.
     Path arg r8=&rbp+0x10 is the string built at
     `0x14082590b–0x14082595c` (wide→narrow chain at
     `0x1408258c0–0x1408258ec`: `0x14017b5c0` convert +
     `0x1401f43e0` base + `0x1408f6d10` concat + `0x14017b6b0`).
2. **Branch-2 blend texture identified and shipped-static:
   `"graphics/ui/mission_thumbnail_d.txtr"` (512x512, fmt2).**
   In `0x140824490` branch 2 (names-equal, `je 0x140825c13` at
   `0x140825886`): desc dims are taken from `[-0x78(%rbp)]`
   (`0x140825c17/1b`: u16 at +0x64/+0x60 — tex+0x60/+0x64 per
   session 6). Provenance of that slot: `0x1401b2530` returns
   the get-or-create texture node into `rax` at `0x140825790`;
   stored to `[-0x78(%rbp)]` at `0x140825795`; slot1 invoked
   (`mov (%rax),%rcx; mov 8(%rcx),%r8; call *%r8` at
   `0x140825799–7a7`) which uploads and fills +0x60/+0x64.
   The node was created from the string built at
   `0x14082573a–0x14082576e`: capacity assignment of literal
   **`0x140b13cd0` = `"graphics/ui/mission_thumbnail_d.txtr"`**
   (python-read), passed as type-1 push arg (`mov $1,%edx` …
   `call 0x1401b2530` at `0x140825790`).
   Shipped file verified: 1,048,601 B, TXTR v3, fmt2, sel 0,
   w=512 @+13, h=512 @+15, levels=1 @+17. After slot1 the
   dims are 512/512, so the branch-2 desc reaches blend
   `0x1406038a0` at `0x140825d09` at exactly the loop size —
   no OOB from this branch in the shipped build. (Contrast
   the placeholder branch `0x140825a9f`: 128x128 fmt3 — the
   OOB side, session 21.)
3. **Transition slot+0xc0 `0x1401413b0` is a constant-true
   stub** (`mov $1,%al; ret`, 3 bytes at `0x1401413b0`,
   followed by int3 pad to its neighbour at `0x1401413c0`;
   sole E8 site `0x14095cdd9` is inside the CRT region —
   address-region identification only). Session-21's sel1
   reading stands refined: the slot+0xc0 gate on `[9a30]`
   (`0x1408e0de9` region) always passes, so the sel1 loop is
   governed solely by `0x1401b19f0`'s return + the 10 ms
   wall budget. No further identity needed (C/H lane).
4. **`0x1401b19f0` one-step budget contexts closed
   (session-20 step 3 / session-14 step 4).** Census re-run:
   E8 sites = exactly 1 (`0x1408e0e4b`, tick sel1); E9 tail
   site = `0x1401b252a` in `0x1401b20d0` (session 8, unchanged).
   So the only one-step caller contexts are: (a) the tick
   sel1 loop (wall-budgeted 10 ms, `cmp $0xa` at
   `0x1408e0e2f`/`0x1408e0e5b` — session 15 finding 3 stands),
   and (b) the `0x1401b20d0` tail-jmp after its full drains.
   No other unbudgeted-drain exception exists; the
   "unbudgeted" concern of session 14 step 4 is closed as
   negative (sel1 is the budgeted path, sel4/full-drain pair
   `0x1401b1f60`+`0x1401b1b60` are the menu transitions).

### Proposed fixes (write-ups only — nothing applied, per GOAL.md)
1. **Guard `w==0` before the flip divide in `0x1401f2e60`**
   (`div %r14d` at `0x1401f314c`): skip the flip loop (or fail
   with `al=0`) when decoded w or h is 0. Why: a decode that
   returns 0 error with a zero dimension #DEs in the flip
   instead of failing cleanly. Risk: none (valid images have
   w,h > 0). Pairs with session-8 fix 1 (stream bounds) at
   the TXTR sibling.
2. **Session-21 fix 1 stands, narrowed:** the blend clamp is
   needed for the placeholder branch (128x128) and the
   ungated `0x140840b50` site only; branch 2 is shipped-static
   512x512 (finding 2). Keeping the fix inside the blend (not
   at callers) remains correct for both remaining sides.
3. Sessions 2–21 fixes stand unchanged.

### Exact next step for the following session
1. **Slot42 family** (`0x1401c37b0` slots +0x150/+0x158/+0x160/
   +0x178): shapes closed unless a result consumer is named
   upstream — low priority, optional.
2. **`0x1401710d0` format identity** (only if a K-relevant
   endpoint appears): which image format the ifstream-shaped
   decoder reads — other-image loaders at the remaining 9
   `0x1401f2e60` sites (`0x1402477ba`, `0x140252dad`,
   `0x1407c5466`, `0x1407c964c`, `0x14080188a`,
   `0x1408021c5`, `0x14082aa21`, `0x1408457bd`) are workshop/
   thumbnail paths; K needs only the file-read endpoint,
   which is closed. Coordinate H if the format matters.
3. K territory is otherwise exhausted at the depth of
   sessions 1–21; remaining open items are cross-lane
   (slot42 naming, `0x1401b2e90` teardown semantics, tick
   selectors) — take the cheapest next concrete lead.

### Symbols/types written this session
- `symbols/SYMBOLS-K.txt`: new entries for `0x1401f2e60`
  (`load_image_file_flip_pixels_by_type`),
  `0x1401710d0` (`decode_image_stream_file_to_rgba_buffer`
  — error-code/w/h shape only, format unnamed),
  `0x1401413b0` (`return_true_stub`, gate endpoint),
  `0x140b13cd0` (data label:
  `mission_thumbnail_d_txtr_path`).
- `types/TYPES-K.h`: session-22 block — flipping-loader
  signature + w/h out slots, inner stream error-code shape,
  branch-2 texture provenance (512x512 shipped), slot+0xc0
  const-true note.
- Scratch: `scratch/s23_1f2e60.txt`, `s23_1710d0.txt`,
  `s23_824490_head.txt`, `s23_6038a0.txt`.
## 2026-12-09 14:45 UTC — session 23 (workshop scan closed: 0x140601630/0x140601a10 register-if-mod.xml-exists, 0x140211b90 contrary write-back confirmed, LodePNG identity proven)

### What I looked at this session
- Executed session-22 next steps 2 (image format identity) and 3
  (cheapest next concrete lead), plus 3r (the remaining 0x1401f2e60
  sites are workshop/thumbnail loads) by closing the only
  never-dissected K loaders the prior logs named: `0x140601630` /
  `0x140601a10` (workshop mod.xml scan) and `0x140211b90`
  (mod.xml workshop_id helper). Step 1 (slot42) carried over.
- Methods: full-body objdump (`scratch/s24_601630.txt`
  `0x140601630–0x140601a08`, `s24_601a10.txt` `0x140601a10–0x140601f92`,
  `s24_211b90.txt` `0x140211b90–0x140211dd4`, `s24_1710d0_full.txt`
  `0x1401710d0–0x140171274`, `s24_1708e0.txt` `0x1401708e0–0x140170a88`)
  plus python PE/.pdata/E8 censuses (correct `off2va` mapping after a
  failed provisional-base attempt returned 0 hits — recorded method bug)
  and RTTI COL/TD/qword scans. Binary sha256 unchanged
  (`d854d69835917fc538e1a47216679729d26550ac96f94fead69109d8480c86e0`).
  Overlap: F/A own the workshop refresh/queue semantics around
  `0x1406001a0` (this session adds only the scan/register file-I/O
  endpoints); no other worker has SYMBOLS for these three functions.

### Corrections to earlier sessions
- **`0x140211b90` is a *writer*, confirmed against the live flow**
  (session-1 hunch "may be a write-back" now proven): it builds
  `<dir>/mod.xml` (`0x140b0f400` via `0x14017b9a0` at
  `0x140211bfc`), handles the `"workshop_id"` field via `0x1408f7620`
  (sole xref of literal `0x140b0f3a8` at `0x140211c6a`), then writes
  the doc back via `0x1401f1320(mgr=[rsi+8], path=&<dir>/mod.xml,
  flag=0)` at `0x140211d2e` with the return ignored (nop, no test).
  It never reads the file. Session-8/9/10's reader search had already
  excluded it; this session's full-body read is the proof.
- **`0x140601630` prototype corrected** (supersedes
  `scan_workshop_mod_directory(void *out_list, const std::wstring &dir)`):
  five parameters — `(rcx→[rbp-0x28], rdx=mgr→r14/[rbp-0x30],
  r8→[rbp-0x40], r9=subdir string→r12/[rbp-0x50], stack holder
  [rbp+0xa8]→rsi/[rbp-0x48])` plus stack flag bytes
  (`[rsp+0x28]=1`, `[rsp+0x20]=0` at `0x14060174b/750`).
- **`0x1401710d0` is a PNG decoder (LodePNG), not generic "image
  stream"** (supersedes session-22's format-open shape; finding 3).
- **Session-1 finding 9's "lists a directory … then per entry builds
  paths and calls `0x140601a10`" refined:** the scan never parses
  `mod.xml`; `0x140601a10` only checks *existence* and registers the
  directory (finding 1). The actual `workshop_id` handling is the
  separate writer `0x140211b90` (finding 2).

### Concrete findings
1. **Workshop scan `0x140601630` (984 B; sole E8 site `0x140600363`
   in `0x1406001a0`, census) → `0x140601a10` (1410 B; 2 sites:
   `0x140601940` scan loop, `0x14060211a` in menu fn
   `0x140601fc0`-family).**
   - Scan (`s24_601630.txt`): converts subdir narrow→wide
     (`0x14017b5c0` at `0x1406016d0`), wide→narrow (`0x1408dcc90` at
     `0x140601700`), user base `0x1401f43e0` (`0x140601734`), join
     `0x1408f6d50`, then lists via `0x1401f0680` at `0x140601764`
     (stack sort flag = 1, `[rsp+0x20]=0`).
     Per entry of ring {items `[rbp-0x68]`, cap `[rbp-0x60]`,
     head `[rbp-0x5c]`, count `[rbp-0x58]`}: find `'/'`
     (`0x140b92fc0` wide literal) via `0x1408dc8f0` at
     `0x1406017ce`, substring from idx+1 via `0x1408dc720` (r9=-1)
     at `0x1406017f7`, append `"/"` (`0x140b851a4`) + r12 subdir
     string (`0x140601876–8a9`) → "dir" temp, append entry basename
     (`0x1406018ea–f0f`), then `call 0x140601a10` at
     `0x140601940` with stack type dword `4` (`[rsp+0x20]=4`) and
     holder `[rbp-0x48]`. Tail: `[holder+0x90]` slot+0x128 notify
     (`0x1406019be`), `0x14024c770` on `[holder+0x98]`
     (`0x1406019d9`), ring clear `0x1408d4f30`.
   - Register-or-skip `0x140601a10` (`s24_601a10.txt`): type dword
     `[rbp+0x67]` (r15d). Type==4: build `<dir>/mod.xml`
     (`0x140b0f400` three sites: `0x140601a7d`/`0x140601af6`/
     `0x140601b54`), existence via `0x1401f0220` (`0x140601aa8`,
     al=1 exists). Type==1: same build, existence via
     `0x140183350` (`0x140601b25`, `test/sete` at
     `0x140601b2a/2c` — 0=exists). Else (default): build
     `<dir>/mod.xml`, temp-copy path, normalize `\\`→`/` in place
     (`0x140601be0–bef`), direct `fopen` via wrapper
     `0x1409afcac` mode `"rb"` (`0x140ae21a8`, python-verified
     bytes `72 62 00`) at `0x140601bfb`, `fclose` on success
     (`0x1409b0454` at `0x140601c08`), `r13b=1` iff open ok.
     **No parse anywhere** — `mod.xml` content is never read here.
     On exists (`test r13b; je` skip at `0x140601c2b`): dedup scan
     of ring at `[holder+0x90]` ({items+0x58, cap+0x60, head+0x64,
     count+0x68}) matching `[entry+0xa8]` name bytes/len `+0xb0`
     (`memcmp` at `0x140601c79`) and type `[entry+0xa0]==r15d`;
     miss → alloc `0x108` (`0x140601cd2`) via `0x1405fd7d0`
     (rcx=alloc, rdx=ring, stack `[rsp+0x30]=0`,
     `[rsp+0x38..48]` from `[arg5+0x13c..0x148]`, float const
     `0x140bb3f10`), push into both rings at holder+0x30/+0x58
     (`0x140601d68`/`0x140601dc7` grow+store), `entry+0xa0=type`
     (`0x140601e06`), `entry+0xd8=gid` (`[rbp+0x6f]` at
     `0x140601df6`), then `0x1405fe1d0` full init at
     `0x140601e18`. Tail loop over `[holder+0x168]` stride-0x10
     name entries (count `+0x170`): build temp, resolve
     (type==4: raw copy at `0x140601ed3–efb`; else
     `0x140182dd0` at `0x140601f0d`), `memcmp` vs entry name
     (`0x140601f27`) → `entry+0xf0=al` (verified-match byte,
     `0x140601f30`). Ends `0x1405fdfc0(entry, holder+0x57)`.
2. **`0x140211b90` (580 B; sole site `0x1408402a5` in
   `0x140840120`-family) — workshop-id write-back, never a read.**
   Builds `<dir>/mod.xml` (literal `0x140b0f400`, python-verified
   `"/mod.xml"`), allocs rapidxml doc `0x4a0` + `0x140190570`
   (`0x140211c42`), handles `"workshop_id"` via `0x1408f7620`
   (`0x140211c6a`, stack `[rsp+0x20]=out holder r14`), then by
   `[rbp+0x4f]`: 0 → serialize current doc via `0x14093c3b0`
   (`0x140211c9c`); ==1 → copy doc string `[doc+8]-[doc]` bytes
   via `0x1409a1120` (`0x140211ce3`, NUL-appended); else empty
   buffer. Writes back via `0x1401f1320` (text `"w"`, flag=0) at
   `0x140211d2e` — **return ignored**. So the `workshop_id`
   lifecycle is: scan registers the directory by existence only
   (finding 1); a separate menu path rewrites `mod.xml` with the
   id field stamped in. A stale/missing `mod.xml` is never
   detected by the scan itself beyond existence.
3. **LodePNG identity proven for the `0x1401f2e60` inner decoder.**
   `0x1401710d0` (420 B pdata; sole caller `0x1401f30ba`) full body
   (`s24_1710d0_full.txt`): stack stream desc zeroed, buffer init
   `0x140170c10` (path r9 at `0x140171118`), open
   `0x1401708e0` (`0x140171143`) with error-state dwords `6`/`8`
   at `[rsp+0xf0/f4]` and vtable pair `0x140ae79b0` (slot
   `0x140169f60`)/`0x140ae7980` (slot `0x140170ff0` — destructor
   shape: frees `[rcx+0x98]`, restores vptr pair), literal
   `"iostream stream error"` immediately after the
   `0x140ae79b0` qword (python-verified). On success it calls
   `0x14016c6c0` (return used as stride at `0x1401711ac`:
   `lea rax+rdi` with rdi=stream) at `0x1401711a7`, then decode
   `0x140173b20(data=*[rsi+8], stream, outbuf=rax+rdi)` at
   `0x1401711ba`. `0x14016c6c0` (head `s24_16c6c0_full.txt`):
   channels dispatch `1→1,2→3,3→2,4→4,else→0` bpp, formula
   `(bpp * [r8+4] * w * h + 7) >> 3` — the classic LodePNG
   `lodepng_maxof`-style size calc (channels × bitdepth × w × h).
   RTTI: COL `0x140bc09d8` → TD `.?AULodePNGState@@` (python-read;
   TD RVA `0xcc9498`), sibling COL `0x140bc0db8` →
   `.?AV?$basic_istream@DU?$char_traits@D@std@@@std@@` — i.e. a
   `LodePNGState` struct wrapped in an ifstream-shaped object.
   Shipped `.png` assets verified PNG sig + IHDR
   (`rom/graphics/template_vehicle.png` 512×512 depth8 colourtype6).
   Conclusion: `0x1401f2e60` = resolve-by-type → LodePNG decode →
   `w*h*4` RGBA buffer → vertical flip. The flip's `div w`
   (session 22) now has a proven upstream: LodePNG returns error
   codes, so `w==0` with eax==0 is unreachable for corrupt files
   (decode fails first) — session-22 fix 1 stands as defensive
   only. Note `0x1401708e0` open uses the same iostream error-state
   machine (state 6/8), and its `0x14016c640` equality check
   compares full desc structs — the "error-state vtable pair" of
   session 22 is now identified as the LodePNG/istream pair.

### Proposed fixes (write-ups only — nothing applied, per GOAL.md)
1. **Log + surface missing `mod.xml` in the scan** (`0x140601a10`
   else-branch `je 0x140601f77` at `0x140601c2e`): today a missing
   or unreadable `mod.xml` silently skips registration — a
   workshop item whose files are present but whose descriptor is
   absent/corrupt vanishes from the mod list with no diagnostic.
   Proposed: log the dir path on the !exists branch (all three
   type arms converge there) so "mod not found" is diagnosable.
   Risk: none (log-only).
2. **Check the `mod.xml` write-back return in `0x140211b90`**
   (`0x1401f1320` at `0x140211d2e`, ignored): a failed write
   (disk full, AV lock) leaves `workshop_id` unstamped while the
   caller proceeds as if registered. Proposed: test the return
   and log/propagate failure. Pairs with session-12 fix 1
   (`fwrite` checks in the writers) — this is the caller-side
   half for the last unchecked `0x1401f1320` site found this
   session. Risk: low.
3. Sessions 2–22 fixes stand unchanged.

### Exact next step for the following session
1. **Slot42 family** (`0x1401c37b0` slots +0x150/+0x158/+0x160/
   +0x178): shapes closed unless a result consumer is named
   upstream — low priority, optional.
2. **Cheapest remaining K lead:** the `0x1405fe1d0` entry-init
   call at `0x140601cc8`/`0x140601e18` (workshop entry full init
   after register) — only if it touches files; endpoint is closed
   (existence-only scan). K territory is otherwise exhausted at
   the depth of sessions 1–23; take the cheapest concrete lead.

### Symbols/types written this session
- `symbols/SYMBOLS-K.txt`: correction lines for `0x140601630`
  (five-arg proto), `0x140601a10` (register-if-exists, three type
  arms), `0x140211b90` (writer, not reader), `0x1401710d0`
  (LodePNG); data references in prose for `0x140b0f400`.
- `types/TYPES-K.h`: session-23 block — scan/register signature,
  three-arm existence dispatch, dedup ring offsets.
- Scratch: `scratch/s24_*.txt`, `scratch/s24_16c6c0_full.txt`.


## 2026-12-09 14:49 UTC — session 24 (mod.xml actually parsed: 0x140211de0 reader + 0x1402119b0 fields, entry init 0x1405fe1d0, refresh/ctor negatives)

### What I looked at this session
- Executed session-23 next step 2 (the `0x1405fe1d0` entry-init call
  at `0x140601cc8`/`0x140601e18` — "only if it touches files").
  It does, via its callee. Methods: full-body objdump
  (`scratch/s25_fe1d0.txt` `0x1405fe1d0–0x1405fe3f6`,
  `s25_fdfc0.txt` `0x1405fdfc0–0x1405fe11b`,
  `s25_fd7d0.txt`+`s25_fd7d0_head.txt` `0x1405fd7d0`,
  `s25_211de0.txt` `0x140211de0–0x14021204a`,
  `s25_2119b0.txt` `0x1402119b0`, `s25_8f7620.txt`),
  python PE/.pdata/E8 censuses (6 sites for `0x140211de0`,
  2 for `0x1408f7620`) and literal reads. Binary sha256
  unchanged (`d854d698…c86e0`, rechecked). Overlap: F/A own the
  workshop refresh/queue semantics around `0x1406001a0` (this
  session adds only the parse file-I/O endpoints); no other
  worker has SYMBOLS for any of the five functions below
  (grep of all SYMBOLS-*.txt + CONFLICTS/overrides this session).
  REJECTED.txt: only the pre-fixed K line and the B line.

### Corrections to earlier sessions
- **Session-23 finding 1's closing sentence is wrong as stated.**
  "`0x140601a10` only checks *existence* and registers the directory"
  and "the scan never parses `mod.xml`" hold for `0x140601a10`
  itself, but its `0x1405fe1d0` init call *does* read and parse
  `<dir>/mod.xml` on every registration (finding 1). The scan
  does not "skip parse entirely" — it registers by existence,
  then parses for display fields. No session-23 address or
  register-offset claim changes; only the "never parses" framing.
- **Session-23 TYPES-K block** ("0x140601a10 … Never parses
  mod.xml") likewise now carries the session-24 addendum below;
  the `0x140211b90` writer twin is the same `<dir>/mod.xml` path
  builder paired with the new reader `0x140211de0` (finding 2).

### Concrete findings
1. **Entry init `0x1405fe1d0` (550 B, pdata; 2 sites
   `0x140601cc8`/`0x140601e18` in `0x140601a10`) reads+parses
   `<dir>/mod.xml` via `0x140211de0`.** Locals: three
   `k_string16` holders at `rbp-0x40`/`-0x30`/`-0x20` (init
   `0x14017b550` at `0x1405fe203`/`215`/`227`). Call at
   `0x1405fe240`: `0x140211de0(rcx=&-0x40, rdx=rbx-holder,
   r8=rdi-dir, r9b=byte [rbp+0x68])`, `al` stored to
   `[rbp+0x58]`. The caller's name string `[rdi+8]`/`[rdi]` is
   copied into `entry+0xa8` (len `entry+0xb0`) at
   `0x1405fe252`/`267`/`26e`; type dword `[rbp+0x60]` →
   `entry+0xa0` at `0x1405fe27d-80`. `entry+0x90` (rsi =
   `lea 0x90(entry)` at `0x1405fe287`) is preset to the literal
   `"[unknown mod]"` (`0x140ba5570`, cap `0xe` at
   `0x1405fe295`, memcpy `0x1405fe2b3`); `entry+0xb8` (r14) and
   `entry+0xc8` (rdi) are preset to `""` (`0x140ae18ee`).
   Only if `[rbp+0x58]!=0` (`cmpb` at `0x1405fe31c`, `je`
   `0x1405fe399`) are the three parsed strings installed
   slot-by-slot (`0x1405fe322-396`): `-0x40`→`+0x90`,
   `-0x30`→`+0xb8`, `-0x20`→`+0xc8`. On parse failure the
   `"[unknown mod]"`/empty defaults stand. Ends with
   `0x1405fdfc0(entry=[rbp+0x40], holder=[rbp+0x48])` at
   `0x1405fe3a1`. **No fopen/file helpers of its own** — all
   disk I/O is `0x140211de0`→`0x1401f1900` (finding 2).
2. **Reader `0x140211de0` (618 B; 6 E8 sites: `0x14046ee72`
   in `0x14046ea00`, `0x14046fe0e` in `0x14046fb20`,
   `0x1405fe240` above, `0x14084027f` in `0x140840120`,
   `0x140844e0a`/`0x140844f60` in `0x140840b50`) — the
   `mod.xml` counterpart of writer `0x140211b90`.**
   Builds `"<dir>/mod.xml"` (literal `0x140b0f400` via
   `0x14017b9a0` at `0x140211e56`), reads via
   `0x1401f1900(mgr, &path, &buf, flag=r9b)` at
   `0x140211e96` (text `"r"`; the flag byte is the scan's
   `[rbp+0x77]` byte forwarded through `[rbp+0x68]` at the
   `0x1405fe1d0` caller). Copies the buffer into the out
   string (`-0x11` slot, NUL via `movb` at `0x140211eb9`).
   On `al!=0` (`test %r14b` at `0x140211eea`): allocs
   rapidxml doc `0x4a0` + `0x140190570` at `0x140211f20`;
   mode dispatch on `[rbp+0x2f]`: 0 → `0x1408d4cd0` +
   `0x140190790` parse at `0x140211f42`; 1 → substring-copy
   idiom (`dec` len at `0x140211f4e`, realloc `0x10` at
   `0x140211f82`) then `0x1408f7620` at `0x140211fb4` with
   `r8 = cmove`-selected (`0x140211fa6`): parse-result
   (`0x27(rbp)`) if eax==0 else 0. Returns `bl` (1 ok at
   `0x140212001` / 0 read-fail). The `0x140840120` caller
   uses it as the read-first twin of the `0x140211b90`
   write-back at `0x1408402a5` (same function, `test %al`
   at `0x140840284`, call `0x14084027f` with `r9b=0`).
3. **Field extractor `0x1402119b0` (reached by tail-jmp
   `jmp 0x1402119b0` at `0x1408f76d1` from `0x1408f7620`,
   which itself finds node `"mod"` — literal `0x140b0f3f8`
   compared at `0x1408f7694`):** reads fields via
   `0x1408f7410`: `"name"` (`0x140ae2764` at `0x140211a1a`,
   default `"Unknown mod"` `0x140b0f388`, 11 chars) →
   out+0x00; `"author"` (`0x140b0f12c`, default
   `"Unknown author"` `0x140b0f370`, 14 chars at
   `0x140211aa7`) → out+0x10 (`lea 0x10(%rsi)` at
   `0x140211a76`); `"desc"` (`0x140b0f3d4`, default `""`
   `0x140ae18ee`) → out+0x20 (`lea 0x20(%rsi)` at
   `0x140211adc`); `"workshop_id"` (`0x140b0f3a8` at
   `0x140211b2a` via `0x1408f3b80` numeric, gated
   `[rsi+0x30]!=0` at `0x140211b1a` / capacity `>=8` at
   `0x140211b48`). All literals python-verified this
   session. So the display name/author/desc on a workshop
   entry come from here, not from the existence scan.
4. **Refresh `0x1405fdfc0` (347 B) and ctor `0x1405fd7d0`
   (525 B) do no file I/O (negatives, session-23 step 2
   remainder).** Refresh: color consts `0xff20160f` /
   `[entry+0x88]!=0`→`0xff27292a` (`0x1405fdfca-e8`) stored
   to `[entry+0x60]+0x68` via `0x14024bbb0`
   (`0x1405fdff4`); `[entry+0xf0]!=0` branch selects
   `0xff55559b`/`0xff37c337`/`0xff37a537` +
   `[rax+0x10]*const(0x140bb413c)` vs else-branch
   `0xff559b55`/`0xff3c3c50` + `*(0x140bb3fa0)`
   (`0x1405fe010-55`), writes `[entry+0x68]+0x68/6c/70`,
   calls `0x14024bbb0` (`0x1405fe082`), `0x140246f00`
   (`0x1405fe095`), sets `[rax+0x8]=0x3ccccccd` /
   `[rax+0xc]=0xbccccccd` (`0x1405fe0b6`/`c1`), clamps
   `[entry+0x14]` (`0x1405fe0e1`), slot+0x110 dispatch
   (`0x1405fe0f0`) + tail-jmp slot+0x110 (`0x1405fe114`).
   Ctor: vptr chain `0x140b93570`→`0x140babb70`→
   `0x140b92b70`→`0x140b75520` (stores at `0x1405fd7ec`/
   `82a`/`874`/`882`), floats from xmm1/2/3 + stack
   `[rsp+0x70]` to +0x8/+0xc/+0x10/+0x14, `1.0f`
   (`0x3f800000`) at +0x28, ring init at +0x30 (lea
   `0x1405fd834`), word 1 at +0x1c, byte from stack `a0`
   at +0x88 (`0x1405fd8a7-af`), `""` init via
   `0x14017b550` at `0x1405fd8c3`, `entry+0xa0=1`
   (`0x1405fd8c9`, overwritten by caller with type).
   Neither references any file helper (call census of
   both slices: string/ring/float/GL-adjacent only).

### Proposed fixes (write-ups only — nothing applied, per GOAL.md)
1. **Log `mod.xml` parse failures at registration** —
   today a corrupt/truncated `mod.xml` that still passes
   the existence fopen (`0x140601a10`) silently installs
   `"[unknown mod]"` (`0x1405fe295`) with no diagnostic,
   indistinguishable from a genuinely unnamed mod.
   Proposed: log `<dir>/mod.xml` at the `al==0` branch in
   `0x140211de0` (`0x140211eed` `je 0x140212001`, `bl=0`
   path) or at the `[rbp+0x58]==0` preset-keep in
   `0x1405fe1d0` (`0x1405fe320`). Pairs with session-23
   fix 1 (log missing `mod.xml` in the scan). Risk: none
   (log-only).
2. **Binary read for the `mod.xml` parse path** (extends
   sessions 2–4 text-mode fixes): `0x140211de0` reads via
   `0x1401f1900` text `"r"` at `0x140211e96`; a CRLF-bearing
   `mod.xml` fails the `fread_s` exact-length check and
   parses as `"[unknown mod]"` instead of its real fields.
   Proposed: use the `"rb"` twin proposed in session-2
   fix 3 at this site. Risk: low (rapidxml tolerates either
   newline form).
3. Sessions 2–23 fixes stand unchanged.

### Exact next step for the following session
1. **Cheapest remaining K lead:** the other five
   `0x140211de0` callers (`0x14046ea00`/`0x14046fb20` —
   app-factory chain J already walks; `0x140840120` —
   verified read-first twin above; `0x140840b50` ×2) —
   confirm each consumes name/author/desc the same way
   (entry+0x90/+0xb8/+0xc8 shapes) or skip; K endpoint is
   closed (read via `0x1401f1900`, text mode).
2. Slot42 family (`0x1401c37b0` slots +0x150/+0x158/+0x160/
   +0x178): shapes closed unless a result consumer is
   named upstream — low priority, optional.
3. K territory is otherwise exhausted at the depth of
   sessions 1–24; take the cheapest concrete lead.

### Symbols/types written this session
- `symbols/SYMBOLS-K.txt`: new entries for `0x140211de0`,
  `0x1402119b0`, `0x1405fe1d0`, `0x1405fdfc0`, `0x1405fd7d0`,
  and data label `0x140ba5570`.
- `types/TYPES-K.h`: session-24 block — workshop entry
  0x108 lifecycle (ctor → init → refresh), three-holder
  parse layout, field-name/default map, writer/reader
  pairing.
- Scratch: `scratch/s25_*.txt`, `scratch/s25_caller*.txt`.

## 2026-12-09 14:53 UTC — session 25 (mod.xml factory callers use holder[1] as basename, menu callers flag=0 vs factory flag=1, slot42 closure: thunk proven, result unconsumed, vtable is a template collision)

### What I looked at this session
- Executed session-24 next steps 1–2: the other five `0x140211de0`
  callers (`0x14046ea00`@`0x14046ee72`, `0x14046fb20`@`0x14046fe0e`,
  `0x140840120`@`0x14084027f`, `0x140840b50`@`0x140844e0a`/
  `0x140844f60`) and the slot42 family (`0x1401c37b0` slots
  +0x150/+0x158/+0x160/+0x178). Step 3 (cheapest lead) taken as the
  slot42 completion-thunk closure.
- Methods: reuse of the session-24 caller windows
  (`scratch/s25_callerA–D.txt`) plus fresh aligned objdump
  (`s26_46ea00_tail.txt` `0x14046ee72–0x140470700`,
  `s26_46ea00_end.txt`/`s26_46fb20_end.txt` tails,
  `s26_slot42.txt` `0x1401c3640–0x1401c3a20`,
  `s26_slot42_caller1/2.txt` windows at `0x140801cc4`/
  `0x140845d5e` + continuations `0x140801ea1`/`0x140845ea5`),
  E8 rel32 censuses (sender 2 sites, setter chain 7 sites),
  python COL/TD/qword reads. Binary sha256 unchanged
  (`d854d69835917fc538e1a47216679729d26550ac96f94fead69109d8480c86e0`,
  rechecked). Overlap: J owns the definition-registry
  semantics of `0x14046ea00`/`0x14046fb20` (PROGRESS-J/
  SYMBOLS-J — the `0x140211de0` call sites and their file
  endpoints are the K delta here, corroborated independently);
  F/A own UGC wire/queue semantics (slot42 shapes only).
  REJECTED.txt: only the pre-fixed K line and the B line.

### Corrections to earlier sessions
- **Session-24 finding 2's framing "the `0x140840120` caller
  uses it as the read-first twin" is incomplete:** the two
  app-factory callers (`0x14046ea00`/`0x14046fb20`) pass
  `r9b=1` (full-path flag) while the two menu callers pass
  `r9b=0` (finding 1). The flag byte is therefore neither
  constant nor caller-irrelevant — it selects the
  `0x1401f1900` path convention at the read site
  (`0x140211e96`). Session-24 SYMBOLS line for `0x140211de0`
  already records the flag; this session pins its values.
- **Session-22/24 slot42 "twin thunk 0x1401c3710" attribution
  refined:** `0x1401c3710` (0x10-byte copy) is never stored by
  `0x1401c3730` — the sender installs only `0x1401c36f0`
  (`[obj+0x20]` at `0x1401c377e`). The twin's owner is
  unidentified (finding 3).
- **Session-3's `0x140b718c8` vtable attribution is a template
  collision (new negative):** the COL at vtable−8 (`0x140be8a00`,
  TD RVA `0xce22d0`) names
  `c_ui_element_dropdown_list<e_tire_type>` by python read —
  i.e. the ctor at `0x1401c36c9` (lea `0x140b718c8`, store
  `[rcx]`) installs a vtable whose RTTI belongs to an unrelated
  instantiated template. The holder's real class name is
  **not** proven by this vtable; do not cite the dropdown
  name for slot42 objects (finding 3).

### Concrete findings
1. **Factory callers (`0x14046ea00`/`0x14046fb20`, flag=1):
   consume holder[1] as the mod basename, silently skip on
   failure.** Both pass `mov $1,%r9b` (`0x14046ee60` /
   `0x14046fdfe`) with three k_string16 holders — rbp+0x88/
   +0x98/+0xa8 (ea00) and rbp+0x70/+0x80/+0x90 (fb20), each
   zeroed+init (`0x14017b550`) — and store `al` to
   `[rsp+0x48]`/`[rsp+0x34]`. Failure is tested via the ring
   count dword at `[rbp+0x48]`/`[rbp+0x58]` (`jbe` to the
   per-entry cleanup tail at `0x14046f70d` / `0x140470656`:
   free temps, `inc` index, loop) — **no log**. On success
   both derive two substrings from holder[1] (the middle
   string): after-last-`'/'` (bytescan vs literal `0x140b851a4`
   at `0x14046ef2d`, substring build at `0x14046ef87–0xa6`),
   then before-`'.'` (literal `0x140ae1f54` = `"."` at
   `0x14046f026`, substring at `0x14046f078–93`), dedup-walk
   the ring (`memcmp 0x1409a1850` at `0x14046f0d0`), then
   register via `0x140471360` (ea00, at `0x14046f118`) /
   the from-file register (fb20). So holder[1] — the
   *author* slot per session-24's `0x1402119b0` out-slot map
   (+0x00 name / +0x10 author / +0x20 desc onto holders
   −0x40/−0x30/−0x20 of `0x1405fe1d0`) — is consumed here as
   a *path-derived basename*, not displayed text. The
   factory path never installs name/author/desc strings on
   a registry entry (no store to +0x90/+0xb8/+0xc8 shapes in
   either tail slice); the display fields exist only on the
   workshop-scan entry (`0x1405fe1d0`, session 24). A
   `mod.xml` whose author field contains a `/` or `.`
   therefore registers under a truncated name.
2. **Menu callers (flag=0): tested, failures silent.**
   `0x140840120`@`0x14084027f`: `xor %r9d,%r9d`, dir =
   `state+0xbdc48`; `test %al; je 0x1408402aa` skips the
   paired writer `0x140211b90` at `0x1408402a5` — on success
   it first copies `[mgr]+0x38` into `[rbp+0]` (`0x140840288–
   293`) as the writer's holder arg. `0x140840b50`@
   `0x140844e0a` (dir = `entry+0xa8`, mgr+8):
   `test %al; je` to the temp-free/exit block; on success
   registers via `0x1407062d0` (`0x140844e3f`, r9d =
   `0x10`/`0x11` by `[rbp+0x418]!=0`). `0x140840b50`@
   `0x140844f60` (dir = holder entry at
   `[r15+0xbdbb0]->+0x90->+0x128->+0x80` +0xa8): `test %al;
   je 0x140845f67` (error-icon/long-string block); on
   success copies holder[0] into `state+0xbdc48` (capacity
   `0x14017ca10` + `memcpy 0x1409a1120`, len → `+0xbdc50`
   at `0x140844f9b`), then builds the temp prefix
   (`0x1401f3e90` + append literal `0x140b92fd8`
   `"StormworksWorkshopVehicle/"` at `0x140844faf/ b5`).
   None of the five callers logs a parse/read failure.
   Note `0x140211de0`'s return is read-success only
   (`mov $1,%bl` at `0x140211ffd` unconditionally after the
   extract call; `xor %bl` at `0x140212001` only on the
   `r14b==0` read-fail path) — a malformed-but-readable
   `mod.xml` returns 1 with default-filled fields at every
   site, so the al-tests above cannot detect corruption.
3. **Slot42 closure (bounded): thunk proven, result
   unconsumed, vtable unpinned.** Ctor `0x1401c36c0` (full
   body): `[obj+8]=0`, vptr `0x140b718c8`, zeroes
   +0x10/+0x18/+0x20, `0xd4b` at +0xc, complete/failed word
   0 at +0x28. Sender `0x1401c3730` (full body): UGC slot
   +0x148 handle → `[obj+0x10]` (old handle unregistered via
   IAT `0x140a97bf0` at `0x1401c376d`), thunk `0x1401c36f0`
   → `[obj+0x20]`, self → `[obj+0x18]`, register via IAT
   `0x140a97bc8` at `0x1401c3791`. The query handler's COL
   (`0x140bcd060`, TD `0x140cda330`
   `CCallResult<c_steam_ugc_query_handler, SteamUGCQueryCompleted_t>`,
   python-read) has **no vtable qword (COL−8) in the image**
   and its CHD self-field is `0xbc2210` — the vtable found by
   qword scan (`0x140b6bf98`→`0x140b6bfa0`, slots
   `0x14061a580`/`0x140619890`) belongs to a different class
   that merely shares the COL slot address space; recorded
   here so nobody cites it for the query handler. Setter
   chain `0x1401c37b0` census: 7 E8 sites (`0x1407c9f3a`,
   `0x140803827`, `0x14082c68d`, `0x14083fee9`, `0x140840093`,
   `0x14084043c`, `0x140840608`); the two read ones
   (`0x140840093`/`0x14084043c`) are followed immediately by
   holder cleanup with **no test of `[obj+0x28]` and no copy
   of `[obj+0x30]`** — the 0x18-byte result is consumed only
   by the Steam callback dispatcher in the identified
   flows. Sender census: exactly 2 sites (`0x140801cc4`,
   `0x140845d5e`), each `alloc 0x48` + ctor `0x1401c36c0` +
   holder-store (`0x14089de00` at `0x140801cab` /
   `0x140845d52`) then `jmp` away (`0x140801ea1` /
   `0x140845ea5`) with no result read. Slot identities for
   +0x148/+0x150/+0x160/+0x178/+0x180/+0x188/+0x190/+0x1f0
   remain shapes-only (SteamAPI names not claimed); the
   `+0x158` site is an indirect `call *%r9` at `0x1401c3821`,
   not a UGC vtable slot (session-14 shape corrected).

### Proposed fixes (write-ups only — nothing applied, per GOAL.md)
1. **Log `mod.xml` read failures at the five `0x140211de0`
   sites** (extends session-24 fix 1): the factory callers
   test only the ring count (`jbe 0x14046f70d` /
   `0x140470656`) and the menu callers `test %al; je` —
   all silent. A missing/corrupt `mod.xml` in a definition
   or workshop folder therefore vanishes with no
   diagnostic. Proposed: log `<dir>/mod.xml` on each failure
   branch. Risk: none (log-only).
2. **Propagate parse-validity from `0x140211de0`:** return
   0 when the rapidxml parse/extract produced no `"mod"`
   node (today `bl=1` unconditionally at `0x140211ffd`
   after a successful text read), so the five al-tests
   above actually detect malformed descriptors instead of
   registering default-filled garbage. Risk: low — callers
   already handle al==0 by skipping registration; well-formed
   files are unaffected.
3. **Factory basename uses the author slot:** `0x14046ea00`/
   `0x14046fb20` derive the registry key from holder[1]
   slash/dot-trimmed. If the intended key is the mod *name*
   (holder[0]) or the directory basename, switch the index
   — flagged as a correctness question for J (registry
   owner), not asserted here. Evidence: finding 1.
4. Sessions 2–24 fixes stand unchanged.

### Exact next step for the following session
1. **Slot42 retired** unless a +0x30 result consumer is
   found upstream of the two menu callers — the identified
   flows never read it (finding 3).
2. **Cheapest remaining K lead:** the `0x1405fe1d0` scan
   callers' flag byte (`[rbp+0x68]` at `0x1405fe240`,
   sourced from `[rbp+0x77]` at the scan site) — pin its
   value(s) at `0x140601cc8`/`0x140601e18` to complete the
   flag map (factory=1, menu=0, scan=?).
3. K territory otherwise exhausted at the depth of
   sessions 1–25; take the cheapest concrete lead.

### Symbols/types written this session
- `symbols/SYMBOLS-K.txt`: new entries for `0x1401c3730`,
  `0x1401c36f0`, `0x1401c36c0`, `0x1401c37b0` (shapes-only
  slot identities, template-collision vtable note).
- `types/TYPES-K.h`: session-25 block — five-caller flag
  map + holder consumption, slot42 holder layout
  {+0 handle, +0x18 self, +0x20 thunk, +0x28 complete/
  failed, +0x30 result 0x18B}.
- Scratch: `scratch/s26_46ea00_tail.txt`,
  `s26_46ea00_end.txt`, `s26_46fb20_end.txt`,
  `s26_slot42.txt`, `s26_slot42_caller1.txt`,
  `s26_slot42_caller2.txt`.

## 2026-12-09 14:57 UTC — session 26 (scan flag byte pinned: scan=0/menu-list=1, 1f0220 mode corrected to text "r", audio/image loader census negative, REJECTED stale)

### What I looked at this session
- Executed session-25 next step 2 (the `0x1405fe1d0` scan-caller flag
  byte `[rbp+0x68]`, sourced from `[rbp+0x77]` at the scan site) and
  the standing cheapest-lead instruction. Slot42 retired per
  session-25 step 1 (no +0x30 consumer found; not re-opened).
- Methods: reuse of session-23/24 slices
  (`scratch/s24_601a10.txt`, `s24_601630.txt`, `s25_fe1d0.txt`)
  plus fresh objdump (`s27_601fc0.txt` window around second
  `0x140601a10` site `0x14060211a`, `s27_1f0220.txt`,
  `s27_16dd20.txt`, `s27_16f9c0.txt`), python PE/.pdata/E8 censuses
  (`.ogg`/`.wav` literal + lea censuses, `0x14016c6c0` caller
  census, `0x1401708e0`/`0x140170c10` caller census), pefile import
  read. Binary sha256 unchanged
  (`d854d69835917fc538e1a47216679729d26550ac96f94fead69109d8480c86e0`,
  rechecked). Overlap: F/A own workshop refresh/queue semantics
  around `0x1406001a0` (flag map is the K file-I/O endpoint only);
  I owns `0x1401f2e60` naming (conflict line stands, session 22).

### Corrections to earlier sessions
- **Session-1 finding 5 / SYMBOLS-K `0x1401f0220` mode was wrong:**
  the existence check opens with narrow `"r"` (text), not `"rb"`.
  Bytes at `0x140b8511c` are `72 00` (`"r\0"`, python-verified this
  session; the genuine binary literal `"rb"` is at `0x140ae21a8`).
  Call is `0x1409afc4c` (fopen_s) at `0x1401f0396` with
  `lea 0x140b8511c,%r8` at `0x1401f038b`, then `0x1409b0454`
  (fclose) at `0x1401f03a8`. Corrected SYMBOLS-K line appended
  (`file_exists_via_open_r`, last-wins). Behavioural note: for an
  existence probe the mode is immaterial (open+fclose, no read),
  so no session-23 scan analysis changes — only the name/mode
  record. The CONFLICTS.md pair (`fs_probe_file_open_read_close`
  (I) vs K) is unaffected in substance.
- **`0x140601a10` arg5 is not a holder alone:** session-23/24
  recorded the stack arg as "holder `[rbp-0x48]`" plus type/gid;
  this session pins the full stack layout (finding 1). The
  session-24 SYMBOLS line for `0x1405fe1d0` ("flag=byte
  `[rbp+0x68]`") is confirmed and now sourced.

### Concrete findings
1. **Scan flag byte pinned: workshop scan passes flag=0,
   menu-list passes flag=1 (+type=3).** `0x140601a10` stack args
   (frame `lea -7(%rsp),%rbp` at `0x140601a2f`): type dword
   `[rbp+0x67]` → r15d at `0x140601a49` (branch selector: 4 →
   `0x1401f0220` existence at `0x140601aa8`; 1 → `0x140183350`
   existence at `0x140601b25` with `sete` at `0x140601b2c`;
   else → direct fopen `"rb"` default branch), gid qword
   `[rbp+0x6f]` → `entry+0xd8` (`0x140601df6`), flag byte
   `[rbp+0x77]` loaded at `0x140601ca7` (existing-entry path) and
   `0x140601ce7` (new-entry path, into r12b) and stored to
   `0x28(%rsp)` at `0x140601cb1`/`0x140601e01` — i.e. stack arg5
   of `0x1405fe1d0`, which reads it as `[rbp+0x68]` at
   `0x1405fe231` (`movzbl 0x68(%rbp),%r9d`) and forwards as `r9b`
   to `0x140211de0` at `0x1405fe240` (the `0x1401f1900` flag).
   - Scan caller `0x140601630`: type=4 (`movl $4,0x20(%rsp)` at
     `0x140601927`), flag=0 (`movb $0,0x30(%rsp)` at
     `0x14060191d`), gid=`[entry+0x20]` → `0x28(%rsp)` at
     `0x140601922`. So scan registrations read `mod.xml` with
     flag=0 (user-relative).
   - Menu-list caller (second `0x140601a10` site `0x14060211a`
     in `0x140601fc0`-family, `s27_601fc0.txt`): type=3
     (`movl $3,0x20(%rsp)` at `0x140602104`), flag=1
     (`movb $1,0x30(%rsp)` at `0x1406020fa`), gid=r14→`0x28(%rsp)`
     at `0x1406020ff`, holder from `[0x128(%rdi)]+0x98` →
     `0x38(%rsp)` at `0x1406020ee/f5`. Type 3 takes the default
     existence branch (resolver + fopen `"rb"`) and reads with
     flag=1 (full-path).
   - Complete `0x140211de0` flag map (all six call sites):
     factory `0x14046ea00`/`0x14046fb20` flag=1 (session 25),
     menu `0x140840120`/`0x140840b50` flag=0 (session 25),
     scan chain flag=0, menu-list chain flag=1 (this session).
     The flag selects the `0x1401f1900` path convention at
     `0x140211e96` (0 = user-relative via `0x1401f43e0` base,
     1 = verbatim full path) — session-25's correction stands
     and is now exhaustive.
2. **Audio/image loader census: no uncovered loader (bounded
   negative).** `.rdata` literal census (python): `.ogg` 538 hits
   (mostly a name table at `0x140b52951`+), `.wav` exactly 1 hit
   (`0x140b87284`), `.mp3`/`.jpg`/`.jpeg`/`.tga`/`.bmp`/`.dds`
   0 hits, `.png` 14 hits. RIP-lea census for `.ogg`/`.wav` VAs:
   `.ogg` (0x140b87228) referenced only at `0x1401a9594`
   (`0x1401a9550` audio dispatch, D lane), `0x140212100`
   (`0x140212050` ext gate), `0x14031edf9` (`0x14031edc0`:
   in-memory suffix compare over a name ring — `lea 0x140b87228`
   at `0x14031edf9`, per-byte compare loop, no file helper in
   head slice; a name filter, not a loader); `.wav`
   (0x140b87284) only at `0x1401a973f` (same `0x1401a9550`).
   LodePNG stride helper `0x14016c6c0` has exactly 4 E8 callers
   (`0x14016dd20`@`0x14016dd71`, `0x14016f9c0`@`0x140170830`,
   `0x1401708e0`@`0x1401709c1`, `0x1401710d0`@`0x1401711a7`) —
   all inside the PNG wrapper cluster; heads of `0x14016dd20`/
   `0x14016f9c0` contain no file helpers (calls are LodePNG
   internals + CRT alloc/free). `0x1401708e0`/`0x140170c10`
   each have exactly 1 E8 caller (`0x1401710d0`). Conclusion:
   the `0x1401710d0` PNG path closed in session 23 is the only
   image-stream loader; no second ifstream-style reader exists.
3. **REJECTED.txt K line is stale-fixed.** `SYMBOLS-K.txt:92`
   (`0x140852a58` function) is superseded by label lines at
   lines 163 and 221 (sessions 12/16, last-wins). The checker
   report was generated before the line-221 correction landed
   or has not been re-run; no action needed from K beyond this
   note. (Importer should re-run `scripts/symbols.py`.)

### Proposed fixes (write-ups only — nothing applied, per GOAL.md)
1. **Text-mode existence probe is harmless; no change proposed**
   for `0x1401f0220` (finding/Corrections: open+fclose only).
   Recorded so the mode correction is not mistaken for a bug.
2. Sessions 2–25 fixes stand unchanged (session-25 fixes 1–3:
   log `mod.xml` failures at five sites, propagate parse-validity
   from `0x140211de0`, factory-basename question for J).

### Exact next step for the following session
1. K territory is exhausted at the depth of sessions 1–26:
   every game-code synchronous file read/write is inventoried
   (CRT fopen census closed session 12; audio/image census
   closed this session), the workshop scan/parse/write-back
   chain is closed (sessions 23–26), and slot42 is retired
   (session 25). Take the cheapest concrete lead if one
   appears upstream (e.g. a new PROGRESS entry from another
   worker naming an uninventoried helper); otherwise this
   lane needs no further sessions.
2. If re-invoked with no new lead: re-check `REJECTED.txt`
   regeneration and CONFLICTS.md K lines; do not re-dissect
   closed helpers.

### Symbols/types written this session
- `symbols/SYMBOLS-K.txt`: addendum lines for `0x140601a10`
  (full stack-arg layout + flag map) and `0x1401f0220`
  (mode corrected to text `"r"`).
- `types/TYPES-K.h`: session-26 block — `0x140601a10` stack-arg
  layout, complete `0x140211de0` flag map, audio/image census
  negative result.
- Scratch: `scratch/s27_601fc0.txt`, `s27_1f0220.txt`,
  `s27_16dd20.txt`, `s27_16f9c0.txt`.
## 2026-12-09 14:56 UTC — session 27 (pdata audit: 8 worker-K function-kind entries converted to label kind; no other worker names a new loader; REJECTED/CONFLICTS stale)

### What I looked at this session
- Took session-26 next step 2 literally: re-check REJECTED regeneration
  and CONFLICTS.md K lines, plus session-26 step 1's "new PROGRESS
  entry naming an uninventoried helper" watcher. K territory itself
  stays closed (sessions 1–26); this session spent itself on the
  symbol-file audit below.
- Methods: python PE audit (`scratch/s28_audit.py`: 26,482-entry .pdata
  map vs all 256 lines of `symbols/SYMBOLS-K.txt` — kind field,
  last-wins resolution, function-entry check); objdump heads of the
  eight pdata-less addresses; E8 rel32 spot-census (`bytes.find`
  pattern with file-offset→VA mapping `.text` 0x400↔RVA 0x1000);
  tails of all ten other PROGRESS files. Binary sha256 unchanged
  (`d854d69835917fc538e1a47216679729d26550ac96f94fead69109d8480c86e0`,
  rechecked). Overlap: F/A/G/H/J/I own the name-conflict counterparts
  in CONFLICTS (finding 3 records only the K-side staleness);
  `symbols.py` itself was not run (read-only standing rule; the audit
  above reproduces its entry-validation check for worker-K lines).

### Corrections to earlier sessions
- **Eight SYMBOLS-K `function` lines now read `label` (last-wins
  correction notes appended this session).** The audit found 9
  function-kind entry violations in SYMBOLS-K: line 92
  (`0x140852a58`, already superseded by label lines 163/221 from
  sessions 12/16 — unchanged by this session) plus eight pdata-less
  leaves still recorded as `function`:
  - `0x140193d50` `serialize_riff_header_to_stream`
  - `0x140193f20` `serialize_wav_fmt_to_stream`
  - `0x1401ad130` `mm_resource_list_move_append`
  - `0x1401ad1a0` `mm_resource_list_remove_and_delete`
  - `0x140193490` `txtr_decoded_hdr_stream_serialize_head`
  - `0x1401937f0` `txtr_file_header_stream_serialize`
  - `0x1401413b0` `return_true_stub`
  - `0x1401c36f0` `steam_ugc_query_completion_copy_result_18`
  None has a `RUNTIME_FUNCTION` entry in the 26,482-entry .pdata map
  (audit `fn_at` = None for each), and each head is a prologue-less
  leaf (objdump: mode-byte `cmpb $0,0x14(%rdx)` + register moves for
  the serializers; `mov 0x10(%rdx),%r8` for 1ad130; `b0 01 c3` for
  1413b0). `symbols.py` entry validation rejects `kind=function` for
  addresses that are not function entries, so all eight would have
  been rejected at the next checker run exactly as line 92 was.
  Caller evidence is unaffected and was spot-reverified this session
  (`0x140193490` E8=1, `0x1401935c0` E8=5, `0x1401ad130` E8=28 — the
  29th recorded site is the indirect/tail forms of sessions 7/9).
  This is the `0x140852a58`/`0x140297840` "label tolerance" precedent
  applied consistently; names and evidence notes are unchanged.
  Post-fix audit: last-wins function violations = [] (0).
- **Procedural note (not a correction to findings):** the first E8
  spot-census attempt this session used a VA-arithmetic form that
  returned 0 for all three targets; the corrected `bytes.find`
  re-run (counts above) supersedes it. Recorded so the next session
  does not re-use the faulty form.

### Concrete findings
1. **Post-fix SYMBOLS-K is entry-clean.** Audit over all 256 lines
   (226 function / 28 data / 2 label entries before the fix;
   37 addresses carry >1 line, all last-wins resolutions land on
   pdata starts except the two `data` globals `0x140cef64f` /
   `0x140d04ad0`, which correctly have no pdata entry). Every
   `function`-kind address is now a .pdata start. `0x140297840` is a
   pdata start (session-12 ternary was wrong only for
   `0x140852a58`, which sits inside `0x140851de0` — audit confirms
   `fn_at(0x140852a58)` = the `0x140851de0` extent).
2. **REJECTED.txt is still the stale pre-fix report** (3 lines total:
   `SYMBOLS-B.txt:21` unusable name; `SYMBOLS-K.txt:92` 852a58
   inside-function). The K line remains even though label lines
   163/221 supersede it — the checker has not been re-run since
   session 16. With this session's eight additional
   function→label corrections appended, the next checker run should
   report zero K rejections; recorded so a future
   `REJECTED.txt` K line citing any of the eight addresses is
   recognised immediately as a stale report, not a new failure.
3. **CONFLICTS.md K staleness (bounded).** Several K-conflict rows
   still display superseded K names, e.g. `0x1401f0220` shows
   `file_exists_via_open_rb` (K) while session-26 appended the
   corrected `file_exists_via_open_r` text-mode line; the same
   generator lag presumably holds for other session-2/3 corrections
   (`0x1401f1320`, `0x140183350`, `0x1401f4350`, `0x1401f1900` flag
   lines). K's evidence-backed names stand in SYMBOLS-K (last-wins);
   no K action is needed beyond this record — overrides.txt remains
   the adjudicator's tool (GOAL.md). New collisions from this
   session's kind conversions: none expected (kind is not a name).
4. **No other worker names an uninventoried synchronous file helper
   (session-26 step-1 watcher negative).** Latest tails re-read:
   A (14:54 server64 cap/reason census, ticket removal — network lane),
   B (vehicle-component tree dispatchers, serializer churn — Ghidra
   checkpoint), C (UI pulse caching, workshop callee heads — noted
   "save-list callees fully mapped", no new loader), D (audio voice
   hash / tickmain single-flight, file-load refill only as a cited
   stall risk in `0x1401ab2b5` — endpoint already inventoried via
   `0x1401a9550`/session-26 census), E (slot93 damage queue
   `0x14072ec10` host-relative correction, 86a4c0 caller reconfirm —
   no file endpoint), F (ticket fetch / peer cap — corroborates A,
   no loader), G (Lua spin/site patches, http chunk — script lane,
   `0x140190180` already inventoried), H (resource teardown naming,
   dead-candidate rings — resource lane already closed here),
   I (threading cadence, rsi-survival CFG — no sync-primitive
   findings, negative), J (microprocessor tree walkers — corrects
   B's vtable framing, no loader). C's 14:55 workshop-callee note
   (`0x140629340`/matcher `0x140257d40` heads) is a UI matcher, not a
   file reader.

### Proposed fixes (write-ups only — nothing applied, per GOAL.md)
- No new fix. Sessions 2–26 fixes stand unchanged.

### Exact next step for the following session
1. Re-invocation trigger for worker-K (per session-26 step 1) is a
   new PROGRESS entry from another worker naming an uninventoried
   helper, or a check-in that names new K addresses. If neither
   appears, K needs no further sessions: the loader inventory is
   closed (CRT fopen census, sessions 12/26), slot42 is retired
   (session 25), and the symbol audit is now entry-clean (this
   session).
2. On a check-in: re-run the audit (`worker-K/scratch/s28_audit.py`)
   against the refreshed REJECTED/CONFLICTS files and confirm the
   eight function→label conversions are accepted (zero K
   rejections predicted). If the checker still rejects any,
   append corrected lines rather than re-dissecting.

### Symbols/types written this session
- `symbols/SYMBOLS-K.txt`: kind conversions
  `function`→`label` (with appended CORRECTION notes) for
  `0x140193d50`, `0x140193f20`, `0x1401ad130`, `0x1401ad1a0`,
  `0x140193490`, `0x1401937f0`, `0x1401413b0`, `0x1401c36f0`.
  No name or evidence text changed; addresses with no .pdata entry
  are now recorded in the kind the checker accepts.
- `types/TYPES-K.h`: no change (layouts unaffected by kind).
- Scratch: `scratch/s28_audit.py` (pdata audit; rerun = the
  step-2 verification), `scratch/s28_block.md` (this entry's source).

## 2026-12-09 14:57 UTC — session 28 (directory-listing guard/CWD pinned byte-exact, UI pulse threading traced, vehicle-load thread-task execute re-confirmed, REJECTED/CONFLICTS unchanged)

### What I looked at this session
- Executed session-27 next steps 1–2: re-ran the pdata audit
  (`scratch/s28_audit.py` — `last-wins function violations: []`, 0),
  re-read `REJECTED.txt` (still 3 lines: B:21 + stale K:92, unchanged
  except for B's session-27 fix still unapplied until the next
  `symbols.py` run) and the K rows of `CONFLICTS.md` (230 lines;
  `0x1401f0220` still shows K's superseded `file_exists_via_open_rb`
  against I — generator lag, as recorded in session 27), and re-read
  all ten other workers' PROGRESS tails (A 14:54, B 14:49, C 14:53,
  D 14:47, E 14:54, F 14:56, G 14:55, H 14:56, I 14:37, J 14:56).
- Took the cheapest concrete K lead the watcher surfaced (no new
  uninventoried helper in any tail; C's `0x1406214a0`/`0x140632530`
  pulses and B's/others' UI entries all endpoint on the already-
  inventoried listing helper): byte-exact re-verification of the two
  oldest open K items — (1) the `0x1401f0680` path-length guard and
  CWD restore, from fresh objdump (`scratch/s29_1f0680_head.txt`,
  `s29_1f0680_tail.txt`) + a fresh E8/E9 rel32 census
  (`scratch/s29_scan.py` → `s29_scan_out.txt`: 43 hits / 30 caller
  fns for `0x1401f0680`, with pdata attribution); (2) the
  vehicle-local thread task (`0x1405493f0`/`0x140549490`/`0x1404be600`)
  threading contract, from fresh objdump
  (`s29_5493f0.txt`, `s29_549490.txt`, `s29_4be600_head.txt`) + qword
  census. Binary sha256 unchanged
  (`d854d69835917fc538e1a47216679729d26550ac96f94fead69109d8480c86e0`,
  rechecked). Overlap: C owns the two UI pulse bodies
  (`c_ui_mission_editor_load_vehicle_view` / `..._load_microprocessor_view`,
  PROGRESS-C pulse47/48) — findings here are only the listing-helper
  endpoint and its threading; I/H own the resource-promise naming
  (finding 3 records only the K-side execute endpoint).

### Corrections to earlier sessions
- **Session-1 finding 2's CWD wording refined (verified this
  session):** the `SetCurrentDirectoryA` restore at `0x1401f0d10` is
  taken **only** on the `ERROR_NO_MORE_FILES` (0x12) exit
  (`je 0x1401f0d04` at `0x1401f0c3c` after the `GetLastError`-shaped
  call at `0x1401f0c33`); the other-error exit
  (`jne` fall-through at `0x1401f0c42`) and the
  `FindFirstFileW`-invalid exit (`je 0x1401f0db3`) skip the restore
  entirely and join the common gate release at `0x1401f0e49`. No code
  in the loop changes CWD (loop head `0x1401f08b0`/tail
  `0x1401f0c25` verified), so the skip is benign today — exactly as
  session 1 recorded, now with the three exit sites pinned.
- **Session-1's "~19 key strings" xref count for the listing helper
  is superseded by the exact census:** `0x1401f0680` has exactly
  **43 E8/E9 rel32 hits in 30 pdata caller functions** (this session),
  not "43 xrefs / 30 callers" as an r2 estimate. The two UI pulse
  sites are additional to session-1's named callers (finding 1).

### Concrete findings
1. **`0x1401f0680` guard and CWD, byte-exact (2102 B, pdata
   `0x1401f0680–0x1401f0eb6`).** Head (fresh objdump): wide→narrow
   convert of the dir (`0x1408dcc90` at `0x1401f06ed`, then
   `0x14017b6b0` at `0x1401f06fb`), buffer free, empty-dir early exit
   (`test [r14+0x10]; je 0x1401f0e56` at `0x1401f0715–1c`), trailing-
   `/` check (`cmpw $0x2f` at `0x1401f0733`, append via wide helper
   `0x1408dcb70` at `0x1401f074a` only if absent: literal
   `0x140b92fc0` = `L"/"`), then the mount-ready gate *before* any
   filesystem work (lock `0x14095e8d0` at `0x1401f0761`, condvar wait
   on mgr+0x50 while `[mgr+0x9c]!=[mgr+0x98]` at
   `0x1401f0790–7a2`, unlock `0x14095e8f4` at `0x1401f07a7`).
   CWD save: CRT `0x1409b85d0(0,0)` at `0x1401f07b5`, strlen loop
   `0x1401f07e7–eb`, copy via reserve+memcpy
   (`0x14017ca10`/`0x1409a1120` at `0x1401f07f9`/`0x1401f0811`).
   **Length guard: `cmpq $0x101,0x10(%r14)` at `0x1401f081f`,
   `jbe 0x1401f087c` (proceed) — wide path length > 0x101 chars
   (257) silently returns an empty listing** via the gate release at
   `0x1401f0848`/`0x1401f086d` → `0x1401f0e56`. Pattern build:
   `lea 0x140b92fb0` (wide L"/*", python-verified bytes
   `2f 00 2a 00`), concat `0x1408f6ed0` at `0x1401f088a`,
   `FindFirstFileW` IAT `0x140a970e0` call at `0x1401f08a2`, loop
   `jne 0x1401f08b0` / `FindNextFileW` IAT `0x140a97100` at
   `0x1401f0c25`. Invalid handle (`cmp $-1` at `0x1401f08b0`,
   `je 0x1401f0db3`) and other-error exits skip the CWD restore
   (Corrections); success exit restores via `FindClose`
   (`0x1401f0d07`) then CWD (`0x1401f0d10`), then the optional sort
   (`cmpb $0,0x310(%rbp)` at `0x1401f0d18`, comparator vtable
   `0x140b6ab60` + `0x1401f0ec0` length-compare leaf, `std::sort`-like
   call at `0x1401f0d59`). Gate release at every exit re-locks,
   `incl [mgr+0x98]`, signals (`0x14095ebc4`), unlocks — the same
   protocol as sessions 2/12.
2. **Caller census (43 sites / 30 fns) and the two UI pulses.**
   Fresh census (`s29_scan_out.txt`): sites include
   recursive-collect self (`0x1401f0525` in `0x1401f04a0`),
   dispatcher sibling-`bin` (`0x14055498d`), `.bin` builders'
   singleton-gated sibling listings (`0x1405d9df8`/`0x1405dc7ec`),
   workshop scan (`0x140601764`), thumbnail writer sites
   (`0x140602e47`, `0x14060319d` in `0x140602cb0`), menu mega-init
   (`0x14083aebd`/`0x14083b456`/`0x14083b876` in `0x14083a7b0`), and
   the two UI pulses below. The pulses are 42 B pdata fragments
   (`0x1406214a0` 42 B, `0x140632530` 42 B), each verified by
   rel32 census to call base `0x140251370` then a worker fn
   (`0x140625750` / `0x140634e80`), and the workers contain the
   `0x1401f0680` sites `0x140621813` etc. / `0x140632786` etc.
   (x4 / x3). At `0x140621813` (fresh objdump): dir built as user
   base `0x1401f43e0` (`0x1406217db`) + join `0x1408f6d50` at
   `0x1406217f2` with the wide literal `0x140ba7398` = L"data/vehicles/tmp"
   (python-verified), flags `[rsp+0x20]=[rsp+0x28]=0` at
   `0x1406217f8/fd`, call at `0x140621813`; the result is then
   case-insensitively sorted via the `0x1408b3ed0` comparator at
   `0x14062189f` and ring-walked. So the load-vehicle and
   load-microprocessor list views enumerate
   `<user>/data/vehicles/tmp/` (mission/tmp) **synchronously inside
   the pulse call chain on the caller's thread** — the stack-flag
   bytes are 0 (no sort inside the helper; the worker sorts after).
   C's dup-check framing (helper used to test "already present"
   before creating a row) is consistent with these sites; K adds
   only the on-disk path and the threading endpoint. No caching
   exists inside `0x1401f0680` (collect-then-return, verified above).
3. **Vehicle-local load thread task re-confirmed (threading
   endpoint closed).** Vtable `0x140b0e630` (qword census: exactly
   1 hit each for slot0 `0x140549490` at `0x140b0e630` and slot1
   `0x1405493f0` at `0x140b0e638`; COL `0x140be8220` → TD
   `0x140ce1ab0` `.?AUc_vehicle_local_thread_task_load@@`,
   python-read). Execute `0x1405493f0` (156 B to the int3 pad at
   `0x14054948c`): packs task fields (path strings at +0xc8/+0xd8/
   +0x110 lens at +0xd0/+0xe0, mgr at +0xc0→+8, bytes at +0x124/125,
   dwords at +0x108/+0x120) into stack args and calls
   `0x1404be600` at `0x140549482`. **Direct E8 census for
   `0x1405493f0` = 0 hits** (virtual-only dispatch through the
   thread queue — as expected for an `mm_thread_task` execute);
   census for `0x1404be600` (2648 B pdata `0x1404be600–0x1404bf058`)
   = exactly 1 hit, the execute call above. Loader body (fresh
   call census over its pdata range): rapidxml parse
   (`0x140190570`/`0x140190790` at `0x1404be895`/`0x1404be8ba`),
   `"vehicle"` node find via `0x140911b90` ×2 (literal
   `0x140b858f8` = `"vehicle"`, python-verified; sites
   `0x1404be93e`/`0x1404bea4c`), plus definition-register helpers
   (`0x1404710f0`/`0x1404714b0` — J's `vehicle_definition_load_and_register_from_file`
   family) and aligned-copy helpers — **no file-read helper call
   inside its own body**: the bytes arrive pre-loaded in the task
   fields (the read happened at task construction, off this path).
   Scalar-deleting dtor `0x140549490` frees the two path buffers
   (lens at +0xe0/+0xd0) and the base subobject, sized-free 0x128
   on flag bit0 — matching the session-1 vtable reading. K
   consequence: vehicle XML *parsing+construction* runs on the
   thread-queue worker thread via this two-slot task; only the
   task's input buffer was read elsewhere (already inventoried).
4. **Audit/watcher negative (session-27 step 2 executed).**
   `s28_audit.py` re-run: `last-wins function violations: []`.
   `REJECTED.txt` unchanged (B:21 still listed despite B's
   session-27 fix line — checker not re-run; K:92 still stale).
   `CONFLICTS.md` K rows unchanged from the session-27 snapshot
   (generator lag). Other workers' tails (re-read this session):
   B 15:05 (participant/dispatcher census, no loader), C 14:53
   (UI pulses incl. the two load views above — no new loader),
   F 14:56 / H 14:56 (resource lane closed, no loader), A 14:54
   (server64 reason census — different binary, no stormworks64
   helper), G 14:55 (script-lane patch specs; `0x140190180`
   already inventoried), D 14:47 / E 14:54 / I 14:37 / J 14:56
   (no uninventoried synchronous file helper named anywhere).
   The session-26 step-1 trigger (a new PROGRESS entry naming an
   uninventoried helper) has **not** fired.

### Proposed fixes (write-ups only — nothing applied, per GOAL.md)
1. **Drop or raise the 257-char listing guard**
   (`cmpq $0x101,0x10(%r14)` at `0x1401f081f`, session-1 fix 1,
   restated with byte evidence): the wide path is a
   `std::wstring` and `FindFirstFileW` handles long paths; the
   bailout silently empties listings for deep Workshop paths
   (`…\steamapps\workshop\content\<id>\…` + vehicle names). Raise
   the cap to a generous sanity bound (e.g. 32767) or remove it.
   Risk: callers with fixed `MAX_PATH` buffers downstream must be
   checked first; the UI list views use wstrings (finding 2), so
   they are safe. Why it matters now: finding 2 proves the two
   load-view pulses hit this helper on plain `data/vehicles/tmp`
   paths — any future deep path under that root silently shows an
   empty list.
2. **Restore CWD on all exits of `0x1401f0680`**
   (collects session-1's CWD note with sites): the restore at
   `0x1401f0d10` runs only on the `ERROR_NO_MORE_FILES` exit;
   other-error (`0x1401f0c42`) and invalid-handle (`0x1401f0db3`)
   exits skip it. Benign today (no `chdir` in the loop), but a
   future edit adding one would leak a process-global CWD change.
   Proposed: route all three exits through the restore. Risk:
   none (restore call only).
3. **Cache/offload the load-view listings** (session-1 fix 3,
   restated with the pulse endpoints): the two pulses enumerate
   `<user>/data/vehicles/tmp/` synchronously via `0x1401f0680`
   on every pulse chain that reaches the worker, with no mtime
   cache. Proposed (design-level): cache keyed by (resolved path,
   directory mtime) or scan on a thread task like the vehicle
   loader (finding 3). Risk: cache invalidation on workshop
   downloads; the thread-task pattern is the safer template.
4. Sessions 2–27 fixes stand unchanged.

### Exact next step for the following session
1. Re-invocation trigger for worker-K (per sessions 26–27) is a
   new PROGRESS entry from another worker naming an uninventoried
   helper, or a check-in that names new K addresses. If neither
   appears, K needs no further sessions: the loader inventory is
   closed (CRT fopen census, sessions 12/26), slot42 is retired
   (session 25), the symbol audit is entry-clean (sessions 27–28),
   and REJECTED/CONFLICTS are stale-generated (this session).
2. On a check-in: re-run the audit (`worker-K/scratch/s28_audit.py`)
   against the refreshed REJECTED/CONFLICTS files and confirm the
   eight function→label conversions are accepted (zero K
   rejections predicted). If the checker still rejects any,
   append corrected lines rather than re-dissecting.

### Symbols/types written this session
- `symbols/SYMBOLS-K.txt`: addendum lines for `0x1401f0680`
  (byte-exact guard/CWD/exit sites, 43-site census), `0x1405493f0`/
  `0x140549490` (vtable qword census, 0/1 direct-call census),
  `0x1404be600` (sole E8 site, no in-body file read).
- `types/TYPES-K.h`: session-28 block — listing-helper gate/CWD
  contract, vehicle-local thread-task field offsets
  (+0xc0 mgr, +0xc8/+0xd8 path strings, +0x108/+0x120 dwords,
  +0x124/+0x125 bytes, sized free 0x128).
- Scratch: `scratch/s29_scan.py`, `s29_scan_out.txt`,
  `s29_1f0680_head.txt`, `s29_1f0680_tail.txt`,
  `s29_5493f0.txt`, `s29_549490.txt`, `s29_4be600_head.txt`,
  `s29_621580_win.txt`, `s29_6325f0_win.txt`.

## 2026-12-09 15:00 UTC — session 29 (two uninventoried cluster helpers dissected: copy-data writer 1f0ee0 + file/tree delete wrappers 1f37a0/1f3910; audit/watcher re-run negative)

### What I looked at this session
- Executed session-28 next steps 1–2: re-ran the pdata audit
  (`scratch/s28_audit.py` — `last-wins function violations: []`, 0),
  re-read `REJECTED.txt` (still 3 lines: B:21, B:174,
  stale K:92 — unchanged) and `CONFLICTS.md` K rows (the
  0x1401f0220 row now shows K's corrected `file_exists_via_open_r`
  — generator refreshed; remaining K disputes are the standing
  naming variants, K evidence stands), and re-read all ten other
  workers' PROGRESS tails (A 14:55 server64 reason census, B
  14:58 Bullet/tree, C 14:57 UI pulses, D/E/F/G/H/I/J — none names
  an uninventoried synchronous file helper; the session-26 trigger
  has **not** fired).
- Took the cheapest concrete K lead left by the audit: the two
  never-inventoried helpers in K's own 0x1401f cluster —
  `0x1401f0ee0` (CONFLICTS row G `write_file_copy_data` vs I
  `fs_write_file_from_buffer`, no K line existed) and `0x1401f37a0`
  (called by the session-20 caller `0x1405d8960` at `0x1405d8cb5`
  in its "other flag branch" but never dissected). Methods:
  full-body objdump (`scratch/s30_1f0ee0.txt`, `s30_1f37a0.txt`
  including the `0x1401f3910`/`0x1401f3a80` siblings in the same
  window), head re-reads of callees (`0x1401f3c20`, `0x1401f4260`),
  python PE/.pdata/E8 censuses (`scratch/s30_scan.py` → counts
  below). Binary sha256 unchanged
  (`d854d69835917fc538e1a47216679729d26550ac96f94fead69109d8480c86e0`,
  rechecked). No r2/REA needed. Overlap: G owns the addon-script
  caller `0x1405d5e10`, A owns the save-thread caller
  `0x1405f4c50` — findings here are only the helper endpoints.

### Corrections to earlier sessions
- **Session-28's "audit/watcher negative" closing claim ("loader
  inventory is closed") was overstated for two helpers.** The CRT
  fopen census (session 12) closes *readers/writers via the CRT
  wrappers*, but the delete family and the copy-data writer were
  only partly inventoried: session 1 recorded the bodies of
  `0x1401f4770` (recursive delete) and `0x1401f4260` (SHFileOperation
  delete) without their `0x1401f37a0`/`0x1401f3910` user-path
  wrappers, and `0x1401f0ee0` had no K record at all. Findings
  1–3 close those gaps; no session-1–28 load-bearing claim
  changes (the session-20 description of the `0x1405d8cb5`
  "other flag branch" is now named: it is the delete call,
  finding 1).
- **Session-20 framing refined:** in caller `0x1405d8960` the
  two branches are not two write forms — branch A
  (`0x1401f1320` at `0x1405d8c4a`) writes the typed XML, branch B
  (`0x1401f37a0(r8d=0)` at `0x1405d8cb5`, verified `xor %r8d,%r8d`
  at `0x1405d8caf` this session) **deletes** the file (flag=0 →
  DeleteFileW path). So a pending vehicle with the branch-B flag
  set has its typed-XML file removed, not rewritten.

### Concrete findings
1. **Copy-data writer `0x1401f0ee0` (169 B, pdata
   `0x1401f0ee0–0x1401f0f89`; exactly 2 E8 sites).**
   `(mgr rcx→rbp, rel_path rdx→rsi, data r8→rdi) -> al`.
   Copies the data buffer into a stack temp `{buf@rsp+0x20,
   len@rsp+0x28}` (aligned alloc `0x1409b6adc` of `len+0x10` at
   `0x1401f0f15` iff len≠0; `memcpy` `0x1409a1120` at
   `0x1401f0f2f`), then calls
   `0x1401f1320(mgr, path, &temp, r9d=0)` at `0x1401f0f42`
   (flag=0 user-relative, text `"w"` inherited). The result is
   kept (`movzbl %al,%ebx` at `0x1401f0f47`, surviving the temp
   free, returned via `movzbl %bl,%eax` at `0x1401f0f71`) —
   unlike the session-12 writers this one **propagates** the
   writer's byte. Sites (census): `0x1405d613e` in `0x1405d5e10`
   (1275 B addon-script writer, G lane; args verified this
   session: `r8=&[rbp+0x67]+0x58` data, `rdx=&-0x51(rbp)` name
   temp, `rcx=r12` mgr) and `0x1405f54d9` in `0x1405f4c50`
   (4079 B save thread task; per-scene-object loop over ring
   `{items+0x100, cap+0x108, head+0x110}`: name via
   `0x1404c8d00` at `0x1405f54c6`, data=`rbx` object, mgr=
   `[r14+0x130]`; result **ignored** — nop then temp free at
   `0x1405f54de–e8`). So one of two callers checks nothing:
   the save task's per-object file writes are fire-and-forget.
2. **File-delete wrapper `0x1401f37a0` (363 B; 11 E8 sites).**
   `(mgr rcx→r14, rel_path rdx, flag_byte r8b→r15d) -> garbage`.
   Builds the absolute user path (convert `0x14017b5c0` at
   `0x1401f37e0` → base `0x1401f43e0` at `0x1401f37ed` → concat
   `0x14093b400` at `0x1401f37fe`), copies it into a temp
   wstring (SSO `movups` if len<8 else alloc `0x140173aa0` +
   `memcpy (len*2+2)` at `0x1401f38ad`), then calls
   `0x1401f3c20(mgr, &temp, r8d=flag&1)` at `0x1401f38c8`.
   **Return ignored** (next insn `and $~1,%edi` at
   `0x1401f38cd`); the function returns whatever the free path
   leaves in eax. Callee chain (head re-read this session):
   `0x1401f3c20` takes the mount-wait gate, wide→narrow
   (`0x1408dcc90` at `0x1401f3cc3`), calls
   `0x1401f4260(narrow, edx=flag)` at `0x1401f3cd0`;
   `0x1401f4260`: flag≠0 (`test %dl` at `0x1401f4287`) →
   `SHFileOperationW` (IAT `0x140a97850` at `0x1401f42ee`,
   fFlags word `0x654` at `0x1401f42be` = FO_DELETE|silent|
   noconfirm shapes, `sete` on zero), flag==0 → `DeleteFileW`
   (IAT `0x140a971e8` at `0x1401f430f`, `setne`). Note the
   wrapper itself does **no** type dispatch — every path is
   user-folder based (unlike the `0x140554680` dual-path
   dispatcher). Sites: `0x14025248d/49f` (70 B fn), `0x140252595`,
   `0x140557679/7d9/869/8b7` (1030 B), `0x1405d8cb5`, `0x140789bf2`,
   `0x1407c70ec/7100`.
3. **Tree-delete wrapper `0x1401f3910` (358 B; 16 E8 sites) +
   recursive body `0x1401f3a80` (415 B; 13 sites).** Identical
   path build (convert at `0x1401f394e`, base at `0x1401f395b`,
   concat at `0x1401f396c`, temp copy at `0x1401f3992–3a25`),
   then `0x1401f3a80(mgr, &temp)` at `0x1401f3a32` — the
   recursive-delete body session 1 recorded without an entry
   name/caller set (mount gate at `0x1401f3b03`, trailing-slash
   handling, `FindFirstFileW` recurse, 257-char bail). Return
   ignored in the wrapper. Sites include the directory-copy
   mount-signal path (`0x1401f232f` in `0x1401f1fa0`), the save
   task (`0x1405f5b28`), the type-16 drain (`0x1408471a3` in
   `0x140846630`), and menu/app-init bulk deletes.
4. **Audit/watcher (session-27/28 step 2 executed).**
   `s28_audit.py` re-run: `last-wins function violations: []`.
   `REJECTED.txt` unchanged (B:21/B:174 + stale K:92 — checker
   still not re-run; K's eight session-27 label conversions
   predict zero K rejections on the next run). `CONFLICTS.md`:
   K rows refreshed (`0x1401f0220` now shows the corrected K
   name; rows for the three families above still show G/I
   variants — adjudicator's tool, K names stand on evidence).
   No other worker tail names a new loader (B 14:58 tree/Bullet,
   C 14:57 pulses, F/H/J closed lanes, A server64-only).

### Proposed fixes (write-ups only — nothing applied, per GOAL.md)
1. **Check the save task's `0x1401f0ee0` result** (`0x1405f54d9`,
   ignored): the helper already returns the writer byte
   (finding 1); the save-thread loop should test it and log the
   scene-object name (`0x1404c8d00` result) on failure, pairing
   with session-20 fix 1 (unchecked typed-XML write in
   `0x1405d8960`). Risk: none (log-only at the caller).
2. **Make the delete wrappers return the delete result**
   (`0x1401f37a0`/`0x1401f3910`): both discard the callee byte
   and return free-path garbage. Propagate `0x1401f3c20`'s /
   `0x1401f3a80`'s result so callers (notably the
   `0x1405d8960` branch-B delete, finding/Corrections) can log a
   failed delete instead of proceeding as if the file were gone.
   Risk: low (all current callers ignore it, so propagation is
   behaviour-identical until a caller opts in).
3. Sessions 2–28 fixes stand unchanged.

### Exact next step for the following session
1. Re-invocation trigger for worker-K (per sessions 26–28, now
   with the cluster gaps closed this session) is a new PROGRESS
   entry from another worker naming an uninventoried helper, or
   a check-in that names new K addresses. If neither appears, K
   needs no further sessions: the loader/deleter inventory is
   closed (CRT fopen census sessions 12/26; delete family this
   session), slot42 is retired (session 25), and the symbol
   audit is entry-clean (sessions 27–29).
2. On a check-in: re-run the audit (`worker-K/scratch/s28_audit.py`)
   against the refreshed REJECTED/CONFLICTS files and confirm
   the eight function→label conversions are accepted (zero K
   rejections predicted). If the checker still rejects any,
   append corrected lines rather than re-dissecting.

### Symbols/types written this session
- `symbols/SYMBOLS-K.txt`: new entries for `0x1401f0ee0`,
  `0x1401f37a0`, `0x1401f3910`, `0x1401f3a80` (all function kind,
  pdata-verified entries; audit re-run clean).
- `types/TYPES-K.h`: session-29 block — copy-data writer +
  file/tree delete wrapper signatures and flag semantics
  (SHFileOperation vs DeleteFileW), caller sets.
- Scratch: `scratch/s30_1f0ee0.txt`, `s30_1f37a0.txt`,
  `s30_scan.py` (pdata+E8 census output inline above).
