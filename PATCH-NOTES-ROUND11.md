# Round 11: merging the matching C (actors, blasts, damage, physics fixes)

Changed/new files: `Game/src/fate.c`, `Game/src/fate_actor.inc` (new, textually
included by fate.c), `Game/src/fate_actor_data.inc` (new, generated).
Built against the NeuFate3 master with MinGW (GCC 13): zero warnings.

## How the new Fate-RE C was used
The recovered C is Watcom-targeted (`#pragma aux`, register-pinning helpers,
absolute-address externs), so it cannot be compiled in as-is. It was used as an
exact *specification* and ported routine by routine, then verified. Where a
routine was still assembly it was ported from the asm.

## Fixes to existing code (found by comparing the master against the C)
- `moving_sprite_physics.c`: wall/floor clip distance is `clip_distance * 2`
  (the port used `xrepeat << 1`); the loop **always advances** after a removal
  (the swapped-in sprite waits a frame); event and impact checks are no longer
  skipped when a sprite was removed.
- `adjust_status_value.c`: real damage rule (difficulty divisor, default 2;
  armor absorbs half; health cap 1000; dead = -1). Used by blasts and attacks.
- `sprite_blast.c`: the blast now also **launches every status-0 sprite tagged
  100/101 in a 1024 box** with the recovered float constants (read from
  FATE.EXE: 1024.0, 1248576.0, 3.0 limit, -400.0), starts their sequences and
  kills actors in range. Explosive barrels now throw their neighbours.

## Actor system (new): `fate_actor.inc`
- **Roster** generated from `board_actor_configuration.c`: 68 actors on boards
  5, 6, 7 (START: 20), 10 and 24, plus the 6 actor templates and the waypoint
  table read from FATE.EXE (DS 0x229d). `restore_board_actor_sprites.c` logic
  creates each actor's sprite at board load.
- **Dispatch** (`actor_dispatch.c`): mode transitions, profile 1/2, modes 1-6.
- **Common** (`actor_common.c`): recovery timer, death (floor snap, collision
  off, death sequence), melee damage (350 units, +-120 degrees; fists 1-in-4
  light hit for 200, real weapons 300), hit-reaction sounds by tile.
- **Combat**: melee for profile 1 (with the grab/knockback attack) and profile
  2 (`..._mode_one.c`), ranged for profile 1 and 2 (`..._mode_two.c`, own
  frame layouts and retargeting), projectile launch (`actor_projectile.c`,
  types 0-5) and damage (`projectile_hit.c`: tags 0x100/0xa00/0x3000/0x4200 ->
  -200/-125/-300/-25).
- **Patrol/engage wrappers** (modes 3-6, from the asm): waypoint patrol (3, 6)
  or stored-destination patrol (4, 5), sight cone of 682, 30-tick visibility
  timer, wake-up when the player attacks within 3000/4000 units, per-mode
  reaction frames.
- **Locomotion**: the real stepper (`sprite_path_motion.c`) with its random
  obstacle avoidance, and `move_actor` turning (256 steps, `advance_clock`
  every 15 ticks).

## Verified
- All 20 START actors fall inside real sectors of START.MAP, and the two
  waypoint patrollers (slots 157, 158) start *exactly* on their first waypoints.
- Host harness (AddressSanitizer + UBSan clean): 20 actors restored; waypoint
  patrol loops; engaged actors shoot; enemy shots damage the player (the
  player's own are ignored); fists kill an actor; five 0x100 hits kill with
  exactly one death sequence; blast kill; boards 5, 6, 7, 10, 24 each run 3000
  ticks. Blast launch math checked against hand calculation.
- Not run in-game (no Windows runtime here).

## Known gaps / approximations (all marked [ASSUMED]/[APPROX] in the code)
1. **No zone router.** `route_actor_toward_target` (route_sectors.c, the
   3,067-line navigation data, an asm resolver) is not ported; actors steer
   straight at their goal with the real stepper + avoidance, so they cannot path
   around walls like the original. This is the next big item.
2. Move scale for the stepper is assumed (4); the original takes it from the route.
3. The player has no sprite, so enemy missiles hit by proximity (160 xy / 6000 z)
   instead of by collision.
4. `player_action` (what wakes actors): melee sets 1 (3000 units), gunfire 2
   (4000) - semantics inferred. Player hit-timer decay is assumed.
5. Actors do not yet open proximity doors; the exact `update_actor_states`
   iteration order is not recovered (slot order used).
6. Player death/respawn is not handled (health stops at -1).
7. Profile 2 has no mode 6 in the data, so it is a no-op.
8. `route` also marks actors as walking (kind 1) - inferred from how the attack
   routines test it.

## Clean C still available for later rounds
crush sectors (`init/activate/trigger/crush_dispatch`), float sprites,
`mainmenu.c` / `run_difficulty_menu.c`, save/load field tables, level scripts.
