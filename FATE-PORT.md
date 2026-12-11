# Fate port of 13Duke - status (round 1)

This tree turns the 13Duke executable into a **Fate** (October 18, 1996 DOS demo)
port. The game layer is ported from the Fate-RE reconstruction; the Build engine
is 13Duke's own C engine (Fate-RE's `src/engine` is a disassembly of the same
Oct 1995 Build snapshot, so it is not re-ported).

Switch: `Engine/src/duke13d.h` -> `FATE_PORT` (default 1). With it set, `main()`
in `Game/src/game.c` calls `fate_main()` and the Duke3D menu/CON/game path is
bypassed. Build with `-DFATE_PORT=0` to get plain 13Duke back.

Run: place the original Fate demo resources next to `13duke.exe` (normally in
`bin/`). `STUFF.DAT` is optional: this port prints a notice when it is absent
and loads loose files directly. The required loose resources include
`PALETTE.DAT`, `TABLES.DAT`, `TILES000.ART` through `TILES011.ART`, and the
requested `.MAP` file. Start `13duke.exe start` (or `alter`, `power`, `power2`,
`basment`, `tst08`..`tst24`, `doors`, etc.). Keys: arrows move/turn, A/D strafe,
Alt+arrows strafe, Shift run, Space jump, Z crouch, PgUp/PgDn look, Ctrl punch,
F1 toggles the diagnostic overlay, Esc quits.

## Round 2 fixes (startup crashes)

- `Game/src/fate.c`: `fate_main()` now calls `_platform_init()` (and
  `setmmxoverlay`) first. Duke's `main()` does this before anything touches video; the
  early `return fate_main()` skipped it, so `SDL_Init(SDL_INIT_VIDEO)` never ran and
  SDL.dll dereferenced a NULL `current_video` inside `setgamemode()`
  (fault address in SDL.dll, reading 0x104).
- `Engine/src/cache1d.c`: removed the whole-GRP CRC32 pass in `initgroupfile()`
  (the `crc32_update()` crash). `groupefil_crc32[]` stays 0. File positions remain
  consistent because `groupfilpos` is data-relative.

## Verification status

Compiled and linked with i686-w64-mingw32 GCC 13 via the repo Makefile.
**Not run against the real demo assets** (none were available), so nothing
below is confirmed in-game. What *was* checked, with a host test harness that
`#include`s `fate.c` with stubbed engine calls:

- Watcom `rand()` reproduces the oracle values recorded in
  `tools/data/start-door-hitscan.json` (seed 1 -> 16838, seed 4 -> 1817).
- The cell-door object sequence (sprite 44: tile 1515, sequences 28 and 29)
  walks the same states as the oracle `trace` array, ending at 1521 with no
  next sequence; the grate (sequence 61) holds tile 1408 then deletes.
- Map-name selection (case-insensitive, 26-entry scan, ".map" appended).
- START hook latch: event 0x405d with a picnum-527 sprite removes it, sets
  flag bit 0 and rewrites wall 761 to tile 1673.
- Input accumulation clamps at +119 forward and decays by 6.

## Ported (source in Fate-RE -> where it lives here)

| Fate-RE | 13Duke | Notes |
| --- | --- | --- |
| `select_map.c`, `startup_strings.c`, `level_name_defaults.asm` | `fate_select_map`, `fate_levels[]` | exact |
| `init_object_sequences.c` | `Game/src/fate_seq.c` | generated verbatim, renamed |
| `start_sequence.c`, `advance_sequences.c` | `fate_start_sequence`, `fate_advance_sequences` | exact, debris spawn stubbed (below) |
| `melee_trigger.c` | `fate_melee` | hitscan clip mask assumed |
| `move_listed_sprite.c`, `add/remove_listed_sprite.c` | same names, `fate_` prefix | exact |
| `moving_sprite_physics.asm` | `fate_move_sprites` | gravity, bounce, settle, scatter, events; wall reflection is analytic |
| `start_hook.c` / `docs/START-HOOK.md` | `fate_start_hook` | sector actions stubbed |
| `collect_input.asm` (keyboard half) | `fate_collect_input` | accel/drag/clamps exact; key bindings mine |
| `player_motion.asm`, `docs/GAMEPLAY.md` | `fate_player_motion` | walk/run scale, strafe, clip radii, jump/crouch, z clamps, turn smoothing |
| `board_setup.asm` (tag-100 objects) | `fate_init_board_sprites` | centring + cstat 0x181 |
| `main.c`, `game_loop.c` | `fate_main` | 120 Hz timer, 40 Hz movement, 10 Hz animation |

## Not done yet (in rough priority order)

1. **Sector activation** (`sector_activation.asm`, 0x28710, 1012 lines) - doors,
   lifts and the per-board registered-sector tables. The START hook calls it
   (stubbed as `fate_activate_sector`), so START's sector 87/76/... events do not run.
2. **Sprite templates** (`sprite_templates[]`, `spawn_template_sprite.c`) - needed
   for debris from broken objects. `rand()` is still consumed in the original
   order so the stream stays aligned.
3. **Sound**: Fate's sound archive/mixer (`load_sound_archive.asm`, `audio_*`).
   All sound ids are already the original numbers and go through `fate_sound()`.
4. **Actors / AI** (`actor_*.asm`, `board_actor_initialization.asm`, 6.5K lines),
   projectiles, weapons, health, crush sectors (`init/activate_crush_*`). This includes
   proximity pickup handling (`sprite_interaction.asm`), inventory updates, weapon
   selection/animation (`weapon_animation.asm`) and projectile firing. These systems
   are not yet wired into `fate_tick()`; Ctrl currently invokes the separate melee
   punch routine only.
5. **Menus, HUD, save/load, config, networking** (`main_menu_*`, `write_game_data.asm`,
   `src/network`). The Duke menu/HUD are bypassed, not replaced.
6. Remaining tail of `moving_sprite_physics.asm` (impact tiles 0x23e/0x262/0x353).
7. Player sprite / `defer_mode_change` knock-back branch of `player_motion.asm`.

## Assumptions to confirm against the real demo

Key bindings; strafe step/limit (8 / 127, chosen to give the documented 24
acceleration); mouse turn scaling; melee hitscan clip mask and weapon mode;
event table lifetime (cleared each update); whether the Fate demo's ART files
load via `loadpics("tiles000.art")` as in Duke.

## Round 3 fixes (game loop and resource validation)

- `Game/src/fate.c`: sample the SDL/Windows timer every frame. Without
  `sampletimer()`, `totalclock` stayed at zero after initialization, so the
  movement and animation accumulators never advanced. The loop now also calls
  `_idle()` after drawing to yield briefly while continuing to pump SDL events.
- `Game/src/fate.c`: check the timer and ART-loader return values, and release
  the timer/engine/group-file state on startup failures. The diagnostic overlay
  now starts hidden; F1 still toggles it.
- `Engine/src/engine.c`: validate ART headers, tile ranges, metadata reads and
  pixel-data bounds before accepting an ART file. Report the specific malformed
  resource instead of continuing with invalid tile offsets. Fail startup if no
  ART files are found.
- `Engine/src/sdl_driver.c`: use `SDL_Surface.pitch` as the framebuffer stride
  rather than assuming it always equals the visible width. `VBE_setPalette()`
  now reports if the active surface is not an 8-bit palettized surface or SDL
  refuses the palette, which will help distinguish a palette-install failure
  from bad image data on the next Windows test.
- `Engine/src/engine_protos.h`: declare `sampletimer()` in the engine API.

The ART checks were run against the supplied DOS demo assets: all twelve ART
files have version 1 headers, valid tile ranges, and exact header-plus-pixel
lengths. The SDL palette path cannot be exercised in this Linux container, and
the MinGW32 compiler is not installed here, so the Windows executable has not
been rebuilt or visually re-tested in this pass.


## Round 4 fixes (timer, palette and SDL mode validation)

- `Game/src/fate.c`: explicitly sample the high-resolution timer in the
  standalone Fate loop; without it `totalclock` never advances and the 40 Hz
  movement / 10 Hz animation steps cannot run. Added clean shutdown on invalid
  map selection, palette failure, video-mode failure and board-load failure.
- `Engine/src/engine.c`: validate the palette file header, shade count, minimum
  required table length and each table read. The supplied `PALETTE.DAT` has 32
  shade lookups and is larger than the tables this original loader consumes;
  the extra trailing bytes are intentionally left unused. The required section
  (768-byte base palette + count + shade tables + 64 KiB translucency table) is
  present in the supplied file.
- `Engine/src/sdl_driver.c`: require the SDL video mode to actually be 8-bit
  palettized before handing its framebuffer to the indexed-colour Build
  renderer. Palette range errors and failed SDL palette application now produce
  diagnostic messages. Framebuffer row stride comes from `surface->pitch`.
- `Engine/src/engine_protos.h`: expose `sampletimer()` and the palette-loaded
  flag to the Fate startup code.

The new ART and palette checks were validated against the provided files with
host-side scripts. This working environment does not have the 32-bit MinGW
compiler or SDL 1.2 development headers/libraries, so these latest source edits
could not be compiled or run against Windows SDL here. The earlier build/test
notes above describe the prior source snapshot, not this new patch.


## Round 5 findings and fixes (Fate table layout)

- `Engine/src/engine.c`: corrected `loadtables()` to match the supplied Fate
  `TABLES.DAT` and the original Fate-RE `src/engine/loadtables.c` layout. The
  file contains 2048 sine-table shorts, a 4096-byte auxiliary block, 320
  radar-angle shorts, then `textfont`, `smalltextfont` and `britable`. The prior
  port read the radar-angle data immediately after the sine table and therefore
  read the brightness table from byte 7424 instead of byte 10880. That wrong
  block contains values outside 0..63; `setbrightness()` passed them to the
  VGA-to-SDL conversion as 6-bit channel values, wrapping the result and
  producing the corrupted palette.
- The 13Duke renderer indexes the Fate radar-angle data around element 640
  (indices 480..800), while Fate's original 1.3D engine indexed it around 160
  (0..320). The 320 original entries are now loaded at index 480 and the
  original 16384 endpoint is set at index 800. The renderer's `getangle()` and
  `dosetaspect()` both use this centred range.
- `tablesloaded` is now exposed to the Fate startup code. A missing or truncated
  `TABLES.DAT` is reported and startup is rejected rather than drawing with
  uninitialized sine/font/brightness tables.
- The supplied file was checked: `britable` at byte 10880 is exactly 1024 bytes
  with values 0..63; row 0 is the identity brightness ramp.
- Weapon pickup and firing are confirmed not implemented in the current C port.
  Fate-RE has the relevant source in `sprite_interaction.asm`,
  `weapon_animation.asm`, `player_projectile.asm` and inventory modules, but
  they need to be ported and connected to the Fate update/render loop. No fake
  weapon behaviour has been added in this patch.
- Escape is intentionally handled as a clean quit in `fate_main()`; this matches
  the current usage text.

Build/run verification: table offsets and values were validated against the
supplied demo `TABLES.DAT` and Fate-RE's recovered loader. A Windows/MinGW
rebuild and visual SDL retest are still required; no executable is included.


## Round 3: presentation frontend (first integration pass)

- With no command-line map argument, startup now plays the fifteen recovered
  presentation cards from `Fate-RE/src/fate/presentation_tables.asm` (tile IDs
  200..214; duration units are 120 timer ticks, as defined by
  `dispatch_timing.c`) and then enters a keyboard-driven frontend.
- The first-pass menu uses the enabled main-menu labels recovered in
  `main_menu_captions.asm` / `main_menu_records.asm`: New Game, Options, Help,
  Quit. Options currently exposes only the port's existing always-run flag;
  Help lists currently wired controls. This is a functional shell, not a full
  port of the DOS menu state machine, options/configuration pages, or save/load.
- Choosing New Game loads `START.MAP`. Passing a map name on the command line
  (for example `13duke start`) skips the intro/menu for development.
- A small status overlay now shows the map and live sector/position. It does
  not claim to be the original status/inventory HUD: the recovered
  `draw_status_banner.asm`, `inventory_panel.asm`, and weapon overlay depend
  on DOS data-segment state and inventory/health structures not yet ported.
- Escape in the menu exits cleanly; Escape during gameplay retains the
  existing clean-quit behavior.

### Round 3 limitations

The intro slideshow uses the exact recovered tile/duration tables, but the
animated 3D intro camera routine is not yet integrated. The main menu's
original rendering/selection assembly is reconstructed as x86 disassembly and
is not directly linkable into the MinGW C port; the current menu is a native
first-pass implementation using the recovered menu labels. The original HUD
values (health, inventory, weapon/ammo) are not displayed because their live
state and update routines have not yet been ported.
