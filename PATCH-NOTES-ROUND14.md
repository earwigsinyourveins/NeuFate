# Round 14: physics/projectile timing (3x too fast) and corpses under crushers

Changed files: `Game/src/fate.c`, `Game/src/fate_actor.inc`.
MinGW build: zero warnings. Both findings come from Fate-RE C and from the
original machine code in FATE.EXE (the new Fate-RE drop only converts menu
captions / VESA / keyboard tables to C; nothing here depends on it).

## 1. Timing: debris, grenades, projectiles and actors were 3x too fast
Your theory was right. The port used one constant, `FATE_TPS = 3`, as the
multiplier for everything that the original scales by `ticks_per_step`.
What the original actually does:
- `faketimerhandler.c` queues one input snapshot every **3 clock ticks**
  (`last_tick += 3`): a fixed **40 Hz** game step.
- `game_loop.c` resets `ticks_per_step` (DS:0x7a994, the C calls it
  `loop_updates`) to 0 each frame and increments it for every queued step it
  consumes. It is the **number of steps** in the frame, normally **1**, not a
  tick count. (Only `game_loop` writes it; found by scanning the executable.)
- Readers (found by scanning FATE.EXE for the address): the moving-sprite
  physics (4 routines), **`update_projectiles`** (3 loads), float sprites, both
  profiles' walk/impact/move routines, the sprite path stepper, encounter
  spawning, inventory scrolling.
The port runs exactly one 40 Hz step per update, so the multiplier is now
`FATE_TPS = 1`. Example: debris dropped 10000 units took 0.15 s before and takes
0.38 s now.
Code that uses a literal 3 in the original keeps 3 (new `FATE_TICS`):
`doanimations` (`TICSPERFRAME`), the use-heal timer and the water timer
(`timer = timer - 3`). Doors and crushers therefore keep their speed.
Actor speed: the move scale passed to the path stepper comes from the router and
is not recovered. Earlier rounds paired an assumed scale of 4 with the (wrong)
multiplier 3, so `FATE_ACTOR_SCALE` is now 12 to leave on-screen actor speed
unchanged. It stays an `[ASSUMED]` value.

## 2. Corpse under an active crusher does not animate
`update_level_effects.c` calls `check_crushed_sprites` twice for a closing
crusher: every frame while it moves, and once more at completion just before
`ceiling_z` is snapped to `floor - 1024`. `crush_sprite` (`flatten_sprite.c`)
then, for a sprite that still maps to an actor (a corpse does), re-runs the death
handling and `start_sequence(slot)`, **with no "already dead" guard**, so each
stroke advances the corpse's sequence stage. The master differed in two ways:
- it returned early for an actor with `kind == 3`, so a corpse was ignored after
  it died; removed;
- it only ran the sprite check while moving, not at completion; added (the
  sprite check is now `fate_check_crushed_sprites`, called both times).
Harness: three strokes on an already-dead corpse give three sequence starts
(was zero); a plain sprite with a sequence restarts it; one with none is flattened.
(The original's "doubling" in this routine is `clipdist`, offset 18, and is
invisible on a non-solid corpse; it is not applied.)

## Not done in this round
The board-environment engine (drag/rotating/swing sectors) is still next.
