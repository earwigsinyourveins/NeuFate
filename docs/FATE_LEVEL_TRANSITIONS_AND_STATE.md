# Fate level transitions and board-state persistence

## Scope

This note documents the transition/persistence pass made against the latest
uploaded `NeuFate4.zip` and `Fate-RE-main (5).zip`. The purpose is to make the
port follow Fate's original board-transition contract, not to introduce a
Duke-style map reset or an invented portal cooldown.

The principal Fate-RE references are:

- `src/fate/teleport_terminals.c` — trigger radius, projectile removal and
  transition blockers.
- `src/fate/gameplay_update.c` — `destination_level` handling, modified-level
  flagging and per-level key-icon preservation.
- `src/fate/save_board_sprites.c` — actor detachment and finalizing active
  animation pointers before saving the outgoing board.
- `src/fate/save_build_map.c` — Build map v7 serialization of map geometry and
  remaining sprites.
- `src/fate/board_loader.c` — original MAP versus modified MOD selection,
  tag clearing, random seed, spawn placement and actor restoration.
- `src/fate/restore_board_actor_sprites.c` — actor sprite reconstruction.
- `src/fate/sector_activation.c` and `src/fate/board_setup.c` — per-level door
  sector identity, original centre and active-state tracking.
- `src/fate/save_level_modifications.c`, `save_write_fields.c` and
  `save_read_fields.c` — save-slot persistence of modified-level flags and
  the associated MOD files.
- `src/fate/projectile_hit.c` — original fatal projectile-hit sprite width.

## Exact terminal contract

The original terminal checker scans up to five entries in the current level's
terminal table. It accepts a terminal only when **both** absolute coordinate
deltas are less than 256 world units:

```c
abs(terminal.x - player_x) < 256 &&
abs(terminal.y - player_y) < 256
```

The strict less-than comparison matters. The original does not have a general
one-second arrival cooldown. It removes the outstanding projectiles before
checking whether moving sprites, floating sprites or active sequences block
travel. NeuFate currently blocks on moving sprites and active sequences; the
separate Fate floating-sprite list/update is not yet ported.

Fate's transition is split across two routines. `teleport_terminals.c` sets the
destination fields. `gameplay_update.c` then:

1. Promotes `destination_level` to the current level and clears the pending
   destination marker.
2. Saves the outgoing board's key icons and marks that board modified.
3. Calls `save_level_and_load_board(old_level, ".MOD")`.
4. Calls `initialize_destination()` with the destination x/y/entry and the
   destination board's modified flag.
5. Restores the destination board's key icons and updates `loaded_level`.

NeuFate keeps this two-phase ordering inside `fate_check_teleport_terminals()`
so the port can handle file failures and roll back safely.

## What the `.MOD` snapshot contains

Fate-RE's `save_build_map.c` writes a standard Build map v7 record:

- player origin x/y/z, angle and sector;
- all sector records;
- all wall records;
- all remaining sprites in Build status-list order.

Before that writer runs, `save_board_sprites.c` removes the first-player/held
sprite where present and saves each actor's position/lotag separately before
deleting its world sprite. This prevents actor sprites from being duplicated
inside the map file; `restore_board_actor_sprites.c` rebuilds them after the
board is loaded.

NeuFate uses the same separation:

- pickups already collected and world objects removed from the live sprite
  list are absent from the `.MOD`, so they do not respawn from the original
  `.MAP` on revisit;
- moved props and other surviving world sprites are written to the `.MOD`;
- actors are removed before `saveboard()` and retained in a per-level bank as
  both their `FateActor` runtime record and their `spritetype` snapshot;
- actor records/sprites are reinserted after a board load;
- key icons, door records and crusher records are saved in per-level runtime
  arrays.

The actor bank keeps more runtime detail than the DOS board writer's position
and lotag snapshot (including the current mode, health and movement state),
while preserving its important lifecycle rule: an actor whose sprite has been
removed after its death sequence must not be spawned again as a live enemy.

## Important animation-save correction

Fate-RE's `save_board_sprites.c` has this operation before saving the map:

```c
for (actor = animatecnt - 1; actor >= 0; --actor)
    *restore_addresses[actor] = restore_values[actor];
```

The Fate-RE build probe in `experiments/probe_build.py` maps these symbols to
`animateptr` and `animategoal`. In other words, the original transition
**commits every active sector/wall animation to its goal before writing the
`.MOD`**. It does not serialize the in-flight animation pointer list and replay
that animation when the board is revisited.

NeuFate previously saved a partial animation state and attempted to rebind the
pointers after reloading the map. That was not equivalent and could leave a
door at an intermediate or inconsistent state. This pass now:

1. saves the outgoing board's door/crusher state;
2. copies the current animated field values for rollback;
3. assigns each animated field its goal value;
4. detaches actors and writes the `.MOD`;
5. clears the outgoing animation pointer count after a successful write.

If the `.MOD` write fails, the port restores the pre-save animated values and
reattaches the actors, leaving the current board playable. This matches the
original completed-animation snapshot while adding a safe SDL-port rollback.

## Door state and automatic proximity

Fate-RE's `board_loader.c` registers door sectors and calculates their centres
only on the first, unmodified MAP load. On a modified-board reload it preserves
the existing `level_sector_ids`, active bits and centre coordinates. The
centre is particularly important for sliding doors: the walls move, but the
registered centre must stay at the original location so the panel can close
back to the correct position.

NeuFate reconstructs the door list after each `loadboard()`, matches each door
by sector ID and restores its saved active bit and original centre. The `.MOD`
contains the finished door geometry; the per-level bank contains the identity,
centre and active state.

Fate-RE's `gameplay_update.c` proximity logic also treats an actor as a door
activator. A hitag-1 door is considered near when the player **or any active
actor on the current board** is within 1500 units in both X and Y. NeuFate's
`fate_update_doors()` now includes the ported actor list in that test; the
previous player-only implementation did not fully match the source.

Automatic doors may close when the player and actors leave the registered
centre. Seeing a door closed after returning is not by itself proof that its
state was lost; it should reopen when the original proximity condition is met.
If it does not, the F1 diagnostics below help identify whether the saved centre
or the transition's destination coordinates are wrong.

## Crusher and sector state

NeuFate saves the board's crusher runtime records per level, including the
sector identity and active/direction/restart fields. The `.MOD` contains the
crusher sector's geometry after active animations are committed. On revisiting
a board, the crusher list is rebuilt from the loaded map and matching records
are restored by sector index. This remains an adapted port; not every
board-specific sector tag/dispatch path from Fate-RE has been ported.

## Why a destination spawn should not immediately return

The four maps present in the supplied master have the following terminal
arrival/return relationships:

| Travel | Destination arrival | Paired return pad | Delta (X,Y) |
|---|---:|---:|---:|
| START → BASMENT | (-2176, 896) | (-2176, 2432) | (0, 1536) |
| BASMENT → START | (12576, 38272) | (12544, 36736) | (32, 1536) |
| START → POWER | (-14039, 13239) | (-3328, 14336) | (10711, 1097) |
| POWER → POWER2 | (-39680, 6144) | (-40448, 6144) | (768, 0) |

Every arrival is outside the 256-unit trigger radius in at least one axis.
Therefore the original terminal table does not cause an automatic return merely
because the player has arrived at those coordinates. A return after the player
moves onto the paired pad is expected. No generic cooldown was added because
that would change the original rule.

F1's diagnostic overlay now reports:

- current level and player x/y;
- last terminal slot and source/destination level;
- the last pad coordinate and destination coordinate.

When a return occurs, record those values. They show which pad actually fired
and whether the player was at the expected destination position. This is much
more useful than guessing based on the visible spawn point.

## Corpse width: confirmed original behavior

The apparent horizontal corpse stretching after a projectile kill is present in
the original Fate-RE C. `projectile_hit.c` explicitly describes the fatal-hit
operation as dropping the actor to the floor, disabling collision and doubling
its `xrepeat` to widen it for the death sequence. The write occurs once on the
fatal transition. NeuFate has an idempotence guard so subsequent hits cannot
multiply the width repeatedly.

NeuFate actor sprites are created with `owner = -1`, so the separate
`start_sequence.c` scale-up for certain player-owned explosion sprites does not
apply to the actor corpse. The remaining one-time horizontal widening is
therefore intentional Fate behavior, not an unintended Duke rendering effect.
It is left intact for source fidelity.

## Persistence boundaries

The `.MOD`/actor/door/crusher state described above is persistent **within the
current game process**, which is what the original level-transition path needs.
It is not yet persistent across application restarts or selectable save slots.
Fate-RE handles that separately:

- `save_write_fields.c` / `save_read_fields.c` serialize `modified_levels` and
  the actor, door and other runtime state;
- `save_level_modifications.c` copies modified `.MOD` maps into the selected
  save slot (except the currently loaded board, which is already represented by
  the active map state).

NeuFate's full save/load menu and this `.MOD` file-copy transaction remain
unported. Do not treat the current in-memory banks plus loose `.MOD` files as a
complete save-slot implementation.

## Validation performed

`tools/port-tests/test_level_state_persistence.py` currently checks 12 source
and data contracts, including:

- the strict terminal radius and projectile-removal ordering;
- `.MAP`/`.MOD` selection and no fallback to an original map after modification;
- finalizing animations before the map snapshot and rolling back on write
  failure;
- door centre/active-state retention and actor proximity triggering;
- actor state/sprite saving and reinsertion;
- saved world sprites and removed pickups;
- all four supported arrival coordinates inside their maps and outside their
  paired return-pad radius;
- the original one-time corpse widening;
- the approved weapon-bob function remaining unchanged;
- F1 transition coordinate diagnostics.

All 12 checks pass. The complete `fate.c` also passes a host GCC GNU89 syntax
check with the Windows compatibility shim. The host check bypasses only the
32-bit `FateCrusher` size assertion because host `long` is 64-bit; it is not a
substitute for the i686 MinGW target build. No full MinGW build or in-game
Windows test was possible in this environment.

## Recommended runtime test sequence

1. Start a fresh game and open a door in START. Leave START through its
   BASMENT or POWER terminal.
2. Return to START and check that the door has the expected geometry and opens
   when the player/actor proximity condition is met.
3. Pick up an item or remove a prop in one board, leave, return and verify it
   does not respawn.
4. Kill an enemy, leave the board, return and verify the enemy does not
   reappear; any remaining corpse should retain the original one-time
   projectile-death width.
5. Use F1 to capture `P`, `PAD`, and `TO` values if a transition appears to
   bounce unexpectedly.
6. Repeat START ↔ BASMENT and START ↔ POWER ↔ POWER2. Check that the generated
   `.MOD` files are writable in the game's map directory.

Please do not delete existing `.MOD` files before backing them up. The delivered
source overlay intentionally contains no map or `.MOD` assets; it only updates
source and documentation.
