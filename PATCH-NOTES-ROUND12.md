# Round 12: wall turrets (activation sprites), board panning, transition audit

Changed/new files: `Game/src/fate.c`, `Game/src/fate_actor.inc`,
`Game/src/fate_environment.inc` (new, included by fate.c).
Built on the NeuFate6 master with MinGW: zero warnings.

## The level-1 wall turret
Cause: the port had no `update_proximity_sprites` at all. Fate-RE
(`board_loader.c`, `proximity_sprites.c`) registers every sprite with tile
**934..937** at board load as an "activation sprite" with its own counter.
START has exactly one: sprite 112, tile 935, at the end of the first crusher
corridor. POWER2 has 16 (tiles 936/937), BASMENT 5.
- idle emitter: within 8192 units and with line of sight to the player it arms
  with a 10/256 chance per update;
- armed lower tile (934/935): fires **one type-5 shot** (the big fire
  projectile, tag 0x4200) at the player's z + 2000, speed 512, then disarms;
- armed upper tile (936/937): fires **type-4 shots every update** while its
  counter runs 1..3 (it advances once per `advance_clock`), i.e. a burst.
`advance_clock` is now computed once at the top of each tick, as in
`gameplay_update.c` (it was computed after the actors ran).
Tested in a harness: silent out of range and without sight; in sight it fires
(53 type-5 shots in 30 s), aimed exactly at the player; bursts for tile 937.

## Board panning (also from initialize_destination / board_environment_panning)
Registered on every board load: floor-pan sectors (tag 4: both floor axes
`(clock>>2)&255`), wall-pan sectors (tag 11: wall x pan), pan walls (wall tag 1:
y pan `~clock`), tag-3 sprites (spin +12), and pan sectors (tags 18..29: floor/
ceiling X/Y at slow/normal/fast, `update_sector_panning.c`). START uses tags 4
and wall tag 1, POWER2 uses 11, 18-29 and 116 pan walls, BASMENT tag 4.

## Level transitions: audit result
Compared the master against `gameplay_update.c`, `teleport_terminals.c`,
`save_board_sprites.c` / `save_level_and_load_board` and `board_loader.c`
(`initialize_destination`). Verified as matching:
- terminal table (field order and values), 256-unit trigger box, gate on
  moving/sequence counts, projectile clearing, last-terminal-wins;
- all six terminal sources and all six destinations fall inside real sectors of
  START/BASMENT/POWER/POWER2, and each arrival is ~1536 units from the return pad;
- animation write-back on save (the original writes each animation to its
  *goal*; `restore_addresses/values` are the animate pointer/goal arrays);
- first-visit-only door registry, `.MOD` save/restore, actors and icons per level,
  player placed at `floor - 8192`, entry used as angle.
I found **no divergence in the transition logic itself**. What *is* still
different on arrival is board content the port does not run yet:
drag sectors (tag 12, 11 in BASMENT), rotating sector (tag 14), swing walls
(wall tag 3), teleport sectors (tag 10, unused on these maps) and the per-board
scripts other than START's. If a specific transition looks wrong, tell me which
(from/to, and what you see) and I can trace that one.

## Notes
- The original doubles **`clipdist`** (struct offset 18, misnamed `xrepeat` in
  the recovered arrays) on death, not `xrepeat`. Leaving `xrepeat` alone, as the
  master does, is therefore at parity: a non-solid corpse's radius is invisible.
