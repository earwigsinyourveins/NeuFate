# Round 8: doors and lifts (sector activation)

Changed file: `Game/src/fate.c` (only).

## What was missing
`activate_sector()` (FATE.EXE 0x28710) was a stub, so no door, lift or sliding
wall moved, and the START hook's 15 sector calls did nothing. It is now ported
from `sector_activation.asm`, with its helpers:

- **Registration** (`board_setup.asm register_door_sector`): at load, every
  sector with lotag 6-8, 0x10, 0x3d-3f, 0x47-49, 0x51-53 or 0xa1-a3 is
  registered (max 31, as in the original) and its centre is the average of its
  wall points.
- **Animation** (`animation.c`, `advance_animation.c`): Build's
  setanimation / getanimationgoal / doanimations, 3 ticks per step, run each update.
  Ceiling and floor movers use velocity 0x30 with acceleration 0x30; wall movers
  use velocity 0x30 with none.
- **Ceiling doors** (6, 8, 3d-3f, 51-53), **floor lifts** (7, 8, 47-49, 51-53),
  **split doors** (8, 51-53 meet at the midpoint), **sliding wall doors**
  (0x10, a1-a3: four wall points slide together, opening/closing against the
  sector centre). Re-activating mid-motion reverses the door (goal swap, velocity 0).
- **Key locks**: 3d/47/51/a1 need the left key, 3e/48/52/a2 the middle,
  3f/49/53/a3 the right. Without it you get a "You need the ... key" message
  (stand-in for `select_item`, whose inventory UI isn't ported).
- **Sounds**: id `0x73 + active + 2*(board > 5)` at the sector centre; none when
  the sector's hitag is 2.
- **Proximity doors** (`gameplay_update.asm`): hitag 1 doors open when the
  player is within 1500 units of the centre and close when they leave.
- **Use key** (`player_motion.asm`): E or Enter, `neartag` range 1024 tag-search 3;
  manual doors (hitag 0), wall switches (wall lotag 2) and sprite switches
  (sprite lotag 4, tile 0x567/0x568 toggle) via `dispatch_hit_event`.
- DS:0x203c is the **right key icon**, so the START hook's `flags |= 1` now
  grants it (opens the 0x3f / lotag 63 door).

## Checked against the real data
Parsed the real `START.MAP`: it registers exactly 31 doors (the original limit);
the 15 hook sectors are all lotag 6 / hitag 2 (silent per the sound rule);
sectors 8, 12, 26 are the lotag 61/62/63 proximity doors. A host harness with
synthetic sectors confirms the open / close / mid-motion reverse goals,
animation speeds, sound ids and key gating match the assembly. Full MinGW build
links with no warnings.

## Not ported / assumed
- Actors also trigger proximity doors in the original (no actor system yet).
- `classify_sector_hit` / `handle_board_hit` (per-level scripts) are not
  recovered: every matching hit is a plain activation.
- Wall switch lotag 7 (pickup-style wall), positioned door sounds (disabled stub
  in the demo) and `interpolation_hook` are skipped.
- Use is edge-triggered on key press; the original's input timing is unknown.
- Not run in-game here: please try the START map doors (walk up to the three
  locked doors; E on switches).
