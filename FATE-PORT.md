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
- `docs/GAMEPLAY_PHYSICS_ITEMS_ROUND2.md`: physics/item integration details.
- `docs/FATE_LEVEL_TRANSITIONS_AND_STATE.md`: Fate-RE transition, `.MOD` board snapshots, actor persistence, door/crusher state and verification notes.

The port deliberately keeps the gameplay layer separate from the Build engine.
A native Fate game layer is the goal; the old engine's low-level services are
not Duke-specific merely because this project inherited them from 13Duke.

## Current playable systems

The current integrated source includes:

- Fate startup, ART/palette/table loading, map selection, the 120 Hz timer,
  40 Hz player update and 10 Hz object-sequence update.
- Fate-oriented player movement, turning, Build collision, jumping/crouching,
  vertical acceleration, shallow-water current and eye-height constraints.
  Vertical motion is adapted from `player_z_motion.c` and the final pose bounds
  from `player_pose_motion.c`. The accepted weapon-bob state machine is retained
  byte-for-byte from the known-good build.
- Fate object sequences, debris templates, moving/pushable world sprites,
  gravity, fixed-point wall reflection, floor settling, keyed sector doors,
  lifts, sliding panels, switches, use/hitscan interactions, crushers, automatic
  door proximity and the START board hook. Full board-specific hit dispatch,
  sector panning, float sprites and fall triggers remain incomplete.
- Health, armor, key, weapon and ammunition pickups for the recovered item
  types. The original 129-entry `{icon_key, sprite_type}` lookup and 6x6
  inventory grid are integrated. The panel uses Fate's original art tiles and
  logical layout, with resolution-scaled clipping; basic mouse pickup/drop/swap
  and a keyboard fallback are implemented.
- Four weapon slots, recovered weapon-frame definitions, lowering/raising,
  primary/secondary attack animations, moving projectile sprites and impact
  sequences. Enemy health, attack response and projectile/melee damage are
  integrated, but actor routing and several mode wrappers remain incomplete.
- Direct playback from the original 164-entry `SOUNDS` archive through
  SDL_mixer, and text records from `TEXT.DAT`.
- Intro presentation, a provisional Fate menu, status-panel art and numbers.
- **Original terminal-based level transitions** for START, BASMENT, POWER and
  POWER2, including `.MOD` board snapshots, per-level key icons, door centres
  and active bits, crusher state, and in-memory actor/sprite restoration.
  Terminal coordinates, destination board indices and entry angles come from
  Fate-RE's `terminal_and_inventory_defaults.c`.

## Teleport/board transition behavior

`fate_check_teleport_terminals()` follows Fate-RE's `teleport_terminals.c` and
`gameplay_update.c`, with the board save/load steps adapted to the Build/SDL
engine:

1. A terminal activates only when both absolute X and Y deltas are strictly
   below 256 world units. The original does not have a generic arrival
   cooldown. The supported destination spawn points are outside the paired
   return-terminal radius; walking back onto the return pad should transition
   back, as in DOS.
2. Outstanding player projectiles are removed before the transition blocker
   is evaluated. Moving sprites and active sequences block travel. Fate-RE
   additionally checks `float_sprite_count`; NeuFate currently has no separate
   float-sprite bank, so this one blocker remains unimplemented.
3. Key icons and board-owned runtime state are recorded for the outgoing
   level. Actor sprites are detached from the world sprite list and their
   runtime records plus sprite templates are kept in the per-level actor bank.
4. Before `saveboard()` writes the outgoing `.MOD`, every live sector/wall
   animation pointer is assigned its goal value. This is the exact behavior in
   Fate-RE's `save_board_sprites.c`: the reconstruction probe maps
   `restore_addresses` to `animateptr` and `restore_values` to `animategoal`.
   If the file write fails, NeuFate restores the in-flight field values and
   actor sprites so the current level remains playable.
5. The Build map writer serializes all remaining world sprites, sectors and
   walls. Pickups already collected and props already removed are absent from
   the `.MOD`; opened/moved doors and other changed geometry are captured at
   the animation goal. A level marked modified must load its `.MOD`; it never
   silently falls back to the original `.MAP` and resurrects old items.
6. On revisit, the saved `.MOD` is loaded. Actor state/sprites are reinserted
   from the per-level bank, key icons are restored, and door sector identities,
   original door centres, active bits and crusher runtime records are
   reinstated. Original door centres are not recalculated from moved sliding
   door walls.
7. Automatic hitag-1 doors use the original 1500-unit proximity test against
   the player **and actors on the current board**. They may close again when
   everyone leaves their centre, matching `gameplay_update.c`.

The F1 overlay now includes the current player coordinates and the last
terminal's source/target coordinates and level. Use those values to diagnose a
reported return transition: the original terminal table's supported arrival
coordinates do not overlap their return terminals, so a return caused solely
by spawn placement would indicate a coordinate or level-selection error. A
transition after physically entering the return pad is expected.

The level snapshots are session-persistent, matching the original transition
path. They are **not yet save-slot persistent across process restarts**. Fate-RE
handles that separately in `save_level_modifications.c`: it serializes game
data (including `modified_levels`) and copies each modified board's `.MOD`
file into the selected save slot. NeuFate's general save/load and `.MOD` copy
workflow remains to be ported.

### Projectile-death sprite width

The horizontal corpse widening is not a Duke-side regression. Fate-RE's
`projectile_hit.c` explicitly doubles an enemy sprite's `xrepeat` once when a
projectile causes fatal damage, with the comment that it widens the sprite for
the death sequence. NeuFate preserves that one-time operation and guards
against repeated hits multiplying it again. Actor sprites use `owner = -1`, so
the separate `start_sequence.c` doubling for player-owned explosion sprites
is not applied a second time. This behavior is therefore intentional in the
original source, even though it looks like horizontal stretching.

## Verification status

The focused `tools/port-tests/test_level_state_persistence.py` suite checks:

- Exact terminal trigger radius and projectile-removal ordering.
- `.MAP`/`.MOD` selection, successful snapshot sequencing and no fallback to
  the original map after a board is marked modified.
- Completing active sector/wall animations to their goals before writing the
  `.MOD`, and restoring their prior values if the write fails.
- Preserving door identity, registered centre and active state by sector ID.
- Automatic door activation by nearby player or actor.
- Actor runtime/sprite snapshot and reinsertion; picked items and changed
  world sprites being retained in the saved Build map.
- Destination coordinates being inside the supplied maps and outside their
  paired return-terminal trigger radius.
- The original one-time projectile death widening and unchanged approved
  weapon-bob function body.
- F1 transition diagnostics for current position and the last terminal.

The current suite passes all 12 checks. The complete `fate.c` also passes a
host GCC GNU89 syntax check with the Windows compatibility shim; the host check
has to bypass the 32-bit `FateCrusher` size assertion because host `long` is
64-bit. This is **not** a substitute for the i686 MinGW build. The full project
has not been compiled with the target cross-compiler here and has not been
verified in the Windows game runtime.

## Remaining gameplay gaps

The next work stays on physics, mechanics and items before expanding enemy AI:

1. **Inventory item operations:** basic 6x6 storage and drag/drop are present,
   but the original `item_groups[48]` combination/replacement behavior,
   scrolling/occupied-row rules, item consumption, and using held items on the
   world have not been ported. Several inventory item types therefore remain
   collectible but not useful.
2. **Player physics integration:** horizontal movement uses Fate's smoothed
   keyboard inputs and Build `clipmove`, and vertical motion follows the
   recovered target/acceleration/water/clamp logic. The original player sprite
   is not yet maintained, so its velocity/cstat fields, complete deferred-hit
   response, actor collision hooks and status/death presentation are incomplete.
   The original water ambience asset is not present in the supplied demo.
3. **Sector/mechanic completeness:** door families, crusher motion and basic
   switch/use paths are present. Full level-specific hit dispatch, sector
   panning, fall triggers and float-sprite updates remain incomplete. Some tag
   dispatch in the generic path is still a conservative fallback rather than
   a full board script.
4. **Actors and enemies:** actor definitions, sprite restoration, health,
   movement and several AI/attack modes are integrated, but route-sector
   navigation and some assembly-only mode wrappers are approximated or
   missing. Enemy behavior is not yet a complete match.
5. **Projectile/actor damage:** projectile and melee damage reaches the actor
   system, but damage/reaction/death behavior still needs broader in-game
   comparison. Some alternate-fist and special attack reactions are incomplete.
6. **Board persistence:** in-session `.MOD` snapshots now preserve world
   geometry/sprites/items; actors and board-owned door/crusher state are kept
   in per-level runtime banks. Save-slot persistence across process restarts
   is still missing, as is Fate-RE's separate `save_level_modifications.c`
   `.MOD` file-copy behavior.
7. **Other mechanics/frontend:** complete float-sprite updates, full sector
   effect dispatch and the POWER2 terminal special case remain incomplete.
   Full menus, options, help, save/load, settings and recorded/network play are
   not complete. Only the four supplied boards are verified as connected by
   the current terminal table; other map routes should not be assumed playable.

## Recommended next porting order

1. Complete the original inventory item-group algorithm: pickup replacement,
   drop combination, held-item use/consumption and scrolling behavior.
2. Tighten player physics/mechanics against Fate-RE: restore player-sprite state
   where required, connect deferred impact impulses to actual hit sources, and
   port sector panning, crushers, falling triggers and proximity/float updates.
3. Restore actor data and actor sprites for START/BASMENT/POWER/POWER2, then
   add actor common state, health, movement, AI modes, attack and death behavior.
4. Connect `apply_projectile_hit()` and `alternate_fire_requested` to the actor
   system so projectiles and both fist attacks affect enemies as in DOS.
5. Port save-slot persistence for `modified_levels` and `.MOD` files, then add
   the missing POWER2 terminal special case.
6. Finish frontend menus, options, help, save/load and other non-gameplay
   presentation features.

Do not port every Fate-RE source file blindly. Fate-RE's exact DOS reconstruction
contains register-bound Watcom C, assembly-only routines, memory-layout aliases
and data tables that the SDL/Build port does not yet expose. Prefer readable C
routines with explicit Build-engine adapters; retain tiny ABI-specific pieces
only where the semantics cannot be reproduced safely in C.
