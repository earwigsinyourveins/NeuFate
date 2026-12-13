# NeuFate — Fate gameplay port status

NeuFate is a port of the October 18, 1996 DOS demo of **Fate**. It is not a
Duke Nukem 3D game port. `FATE_PORT` is enabled by default and the entry point
in `Game/src/game.c` dispatches directly to `fate_main()`, bypassing the Duke
menu, CON scripts, player controller, weapons and actor gameplay.

The Build engine underneath is retained as a runtime dependency. Its sector,
wall, sprite, collision, ART, palette and rendering code is the engine Fate was
built on. Removing those files just because they share the old Duke source tree
would remove engine services that Fate itself needs. Duke-only game logic may
be removed later after a dependency audit; the Build engine should not be
confused with Duke gameplay.

## Current source organization

- `Game/src/fate.c`: current Fate game loop and the adapted gameplay systems.
- `Game/src/fate_seq.c`: recovered object sequence definitions.
- `Game/src/fate_templates.c`: recovered debris/object templates.
- `Engine/src`: Build engine, SDL platform layer, map loader, collision and
  rendering services.
- `bin/`: the supplied demo maps and original Fate data files.
- `docs/FATE_GAMEPLAY_AUDIT.md`: source-by-source status and remaining work.

The port deliberately keeps the gameplay layer separate from the Build engine.
A native Fate game layer is the goal; the old engine's low-level services are
not Duke-specific merely because this project inherited them from 13Duke.

## Current playable systems

The current integrated source includes:

- Fate startup, ART/palette/table loading, map selection, the 120 Hz timer,
  40 Hz player update and 10 Hz object-sequence update.
- Fate-oriented player movement, turning, collision, jumping/crouching and
  weapon bob. The currently accepted bob calculation is retained unchanged.
- Fate object sequences, debris templates, moving/pushable world sprites,
  basic sector doors/lifts, key checks, use/hitscan interactions and the START
  board hook.
- Health, armor, key, weapon and ammunition pickups for the mapped item types.
  The full 6x6 inventory-record table is still not ported.
- Four weapon slots, recovered weapon-frame definitions, lowering/raising,
  primary/secondary attack animations, moving projectile sprites and impact
  sequences. Enemy health/damage is not yet implemented.
- Direct playback from the original 164-entry `SOUNDS` archive through
  SDL_mixer, and text records from `TEXT.DAT`.
- Intro presentation, a provisional Fate menu, status-panel art and numbers.
- **Original terminal-based level transitions** for the map links included in
  this demo archive: START, BASMENT, POWER and POWER2. The exact coordinates,
  destination board indices and entry angles come from Fate-RE's
  `terminal_and_inventory_defaults.c`.

## Teleport/board transition behavior

`fate_check_teleport_terminals()` is adapted from Fate-RE's
`teleport_terminals.c` and `gameplay_update.c`:

1. A terminal is reached when both absolute horizontal coordinate deltas are
   less than 256 world units.
2. Outstanding player projectiles are removed first.
3. Travel waits until moving sprites and active object sequences have settled.
4. The destination board is loaded using the original Fate level-name table.
5. The recovered destination X/Y and entry angle replace the board's default
   spawn when both destination coordinates are nonzero. `updatesector()` finds
   the new player sector and eye height is set to floor minus 8192.
6. Key icons are saved per board and restored on arrival. Health, armor,
   effects, unlocked weapons and ammunition remain in player state.
7. Board-owned sprite, sequence, projectile, door and animation lists are
   rebuilt. Movement and attack latches are cleared so old-board input does
   not leak into the new board.

Fate-RE also gates travel on `float_sprite_count`. NeuFate does not yet have a
separate floating-sprite list, so this pass gates on moving sprites and active
sequences only. The level-5/POWER2 special terminal invokes
`apply_terminal_special_case()` in the original; no recovered C body is
available, so its unique effect is explicitly not fabricated. The port displays
an informational message when that terminal is reached.

## Verification status

The teleport routine was exercised in an isolated GNU89 harness built from the
actual source table and function. It covered:

- START → BASMENT, including destination coordinates and angle.
- BASMENT → START and per-board key restoration.
- START → POWER.
- POWER → POWER2 and POWER2 → POWER.
- The moving-sprite and active-sequence travel gates.
- Projectile removal before a blocked transition.
- A failed board load leaving the current level selected.

The harness compiled with `gcc -std=gnu89 -Wall -Wextra -Werror` and its checks
passed. The full project was not built with i686 MinGW here, and the changes
have not yet been tested in the Windows game runtime. The host environment
lacks the cross-compiler; the successful harness is not a substitute for the
user's full MinGW build or in-game route testing.

## Remaining gameplay gaps

The most important incomplete Fate systems are:

1. **Actors and enemies:** no complete actor restoration, health table, AI
   dispatch, enemy movement, attack modes, damage reactions or death handling.
   This is the largest blocker to a faithful playable game.
2. **Projectile/actor damage:** moving projectile sprites and prop impacts
   exist, but Fate-RE's `apply_projectile_hit()` and actor damage side effects
   are not integrated. Fist secondary fire still lacks the original
   `alternate_fire_requested` actor response.
3. **Full inventory:** the 6x6 inventory grid and its 129-entry record lookup
   table are not yet present. Only directly mapped status/key/weapon/ammo
   pickups work.
4. **Level effects:** sector panning, fall triggers, crushers, proximity/float
   sprite updates and several sector/board scripts remain incomplete.
5. **Board persistence:** revisiting a level reloads its MAP but does not yet
   save/restore every changed wall, sector and sprite as Fate does.
6. **Same-level terminal special case:** POWER2's second terminal calls an
   unrecovered special-case routine.
7. **Frontend and persistence:** full menus, options, help, save/load, settings
   and recorded/network play are not complete.

## Recommended next porting order

1. Port the actor data/restore path for the maps in this demo, starting with
   the board actor configuration and `restore_board_actor_sprites.c`.
2. Port actor common state, health, death handling and the C actor-profile modes
   needed by the actors actually present in START/BASMENT/POWER/POWER2.
3. Connect `apply_projectile_hit()` and `alternate_fire_requested` to that actor
   state so all three weapons and both fists affect enemies as in DOS.
4. Add sector panning, fall triggers, float/proximity sprites and crush behavior
   using Fate-RE's matching modules.
5. Recover `record_lookup_entries[129]` and port the full 6x6 inventory grid.
6. Add board modification save/restore and the missing special terminal effect.

Do not port every Fate-RE source file blindly. Fate-RE's exact DOS reconstruction
contains register-bound Watcom C, assembly-only routines, memory-layout aliases
and data tables that the SDL/Build port does not yet expose. Prefer readable C
routines with explicit Build-engine adapters; retain tiny ABI-specific pieces
only where the semantics cannot be reproduced safely in C.
