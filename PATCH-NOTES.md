# NeuFate / Fate source patch

This package contains only the edited files from the original `NeuFate/` project tree. Paths are preserved so the archive can be extracted over the original project directory.

## Files

- `NeuFate/Game/src/fate.c`
- `NeuFate/Engine/src/engine.c`
- `NeuFate/Engine/src/engine_protos.h`
- `NeuFate/Engine/src/sdl_driver.c`
- `NeuFate/FATE-PORT.md`
- `NeuFate/PATCH-NOTES.md`

## What changed

- Advance Build's `totalclock` from Fate's standalone frame loop using `sampletimer()`. This is the key gameplay-input/update fix: Fate's movement and animation are clock-driven.
- Yield between frames and continue pumping SDL events.
- Start with the F1 diagnostic overlay hidden; F1 still toggles it.
- Validate ART file headers, tile ranges, metadata reads and pixel bounds.
- Validate `PALETTE.DAT` and all required shade/translucency table reads; reject missing/truncated tables instead of rendering with uninitialized palette state.
- Require an actual 8-bit palettized SDL surface, report palette installation failures, and use the actual SDL framebuffer pitch.
- Clean up the timer, keyboard and engine/group-file state on supported startup failure paths.

## Apply

Extract this ZIP into the directory containing the original `NeuFate/` folder and allow the six files to overwrite their counterparts. This is a cumulative package: it includes the earlier timer/input and SDL validation fixes plus the new Fate `TABLES.DAT` correction. Alternatively, apply the incremental round-5 diff from the existing patched project root.

Keep the original game data beside the executable (normally `NeuFate/bin/`). `STUFF.DAT` remains optional; the loose `PALETTE.DAT`, `TABLES.DAT`, `TILES000.ART` through `TILES011.ART` and selected `.MAP` file are used.

## Verification and limitations

- Host-side validation passed for all twelve supplied ART files: version 1, legal tile ranges, complete metadata and exact pixel-payload end offsets.
- The supplied `PALETTE.DAT` contains 32 shade lookups. Its required base palette, shade table and 64 KiB translucency section are present; the extra 57,344 trailing bytes are preserved and remain unused, as in the original loader.
- A Windows/MinGW rebuild and interactive SDL test were not possible in this environment: `i686-w64-mingw32-gcc` / `g++` and `windres` are unavailable. No executable is included. The new table parser was checked against the actual supplied `TABLES.DAT` and a host C syntax harness; visual palette confirmation still requires a Windows run.


## Round 5

- Corrected `TABLES.DAT` parsing to Fate's actual 11904-byte DOS layout.
- Moved the 320-entry Fate radar-angle table into the 13Duke renderer's expected
  centred index range (480..800), including the original endpoint.
- Made `tablesloaded` visible to Fate startup and fail early on missing/truncated
  engine tables. This also fixes the corrupted SDL palette: `britable` is now
  read from offset 10880, where its values are 0..63 as `setbrightness()`
  expects.
- Confirmed that weapon pickups, inventory and projectile firing remain
  unported; documented exact Fate-RE source modules for that next milestone.
- Escape remains an intentional quit key, with the existing cleanup path.
