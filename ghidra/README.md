# Ghidra config

A shared symbol map for `stormworks64.exe` that loads into anyone's Ghidra project: function
and global names, function signatures, struct types, and short evidence notes. It grows every
few hours as the workers name things, and it is the base for turning the binary into readable,
well-named code over time.

This folder is not a Ghidra project and contains nothing from the game. It is our own naming
and notes keyed by address. To use it you need your own copy of the game.

## What's here

- `symbols.txt`: every name we're confident about, one per line. Generated, don't edit by hand.
- `types/`: C headers with the structs and classes we've recovered. `00-base.h` holds shared
  basics (stdint names, MSVC `std::string` and `std::vector` layouts); `TYPES-<X>.h` come from
  worker X.
- `overrides.txt`: hand-made decisions that beat any worker's name (settled conflicts, fixes).
- `CONFLICTS.md`: addresses where workers disagree, and names used at more than one address.
  Generated.
- `scripts/PhysicsWorksApply.java`: loads the types and `symbols.txt` into a program.
- `scripts/PhysicsWorksExport.java`: writes the names you gave in Ghidra out in the same format.

## Load it into Ghidra

The addresses only fit one build: the script checks the SHA-256 at the top of `symbols.txt`
against your executable and stops if they differ (pass `force` to apply anyway).

GUI:

1. Import your `stormworks64.exe` and let auto-analysis finish (it's a big binary, give it a while).
2. Window > Script Manager > Manage Script Directories, add this repo's `ghidra/scripts`.
3. Run `PhysicsWorksApply.java` (category PhysicsWorks) and pick this `ghidra/` folder.

Headless:

```sh
analyzeHeadless /path/to/projects stormworks -import /path/to/stormworks64.exe \
  -scriptPath /path/to/PhysicsWorks/ghidra/scripts \
  -postScript PhysicsWorksApply.java /path/to/PhysicsWorks/ghidra
```

It's safe to run again after pulling new names. It renames functions (a `Class::method` name
creates the class namespace), creates functions at addresses where Ghidra didn't make one, applies
signatures, creates labels for data, and adds the evidence note as a plate comment (functions) or
end-of-line comment (data), then prints a summary of what it applied and skipped. It doesn't
delete anything, and comments you wrote yourself are kept: its own comment lines start with
`PhysicsWorks:` and are the only ones it replaces. It does replace function names with ours.

## Format

```
address | kind | name | signature | comment
0x140174e40 | function | time_ms_since_start | int32_t time_ms_since_start(void) | [override] ...
```

- `address`: virtual address, image base 0x140000000. For functions, the entry point.
- `kind`: `function`, `data` or `label`.
- `name`: snake_case, `Class::method` for methods of a known (RTTI) class. Default tool names
  (`FUN_`, `fcn.`, `sub_`, `DAT_`) aren't accepted.
- `signature`: optional C prototype. Types from `types/` can be used.
- `comment`: the evidence. In `symbols.txt` it starts with the source tag, e.g. `[A]` (worker A's
  symbol file), `[B/ghidra]` (exported from worker B's Ghidra session) or `[override]`.

## How it's built

`scripts/symbols.py` merges these sources, highest priority first:

1. `ghidra/overrides.txt`
2. each worker's `symbols/SYMBOLS-<X>.txt`, written as it names things
3. each Ghidra worker's `symbols/GHIDRA-<X>.txt`, exported from its Ghidra checkpoint by
   `scripts/export_checkpoints.sh` (which runs `PhysicsWorksExport.java` headlessly)

It checks every line against the executable before accepting it: a function has to start a
function in the PE exception table (`.pdata`) or sit in `.text` outside all of them (a leaf
function), so call sites and addresses inside other functions are rejected. When two workers give
one address different names, the higher-priority source wins (ties go to the alphabetically
first worker) and the address is listed in `CONFLICTS.md` until a line in `overrides.txt`
settles it. The scheduled check-in job reruns all of this every few hours, then regenerates the
progress bar, whose "functions named" count comes from `symbols.txt`.

## Contributing names

Open a pull request that adds lines to `overrides.txt`, each with its evidence (what the function
calls, which strings it uses, who calls it). If you named things in your own Ghidra project, run
`PhysicsWorksExport.java` on it to get them in this format.
