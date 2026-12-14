# NeuFate current issue audit — 2026-12-14

This audit is based on the newly supplied `NeuFate4.zip` master and
`Fate-RE-main (5).zip`. The matching Fate-RE C sources are the reference for
behavior; Build/13Duke code is retained only where it provides shared engine
services such as map loading, sectors, walls, sprites, collision, ART and
rendering.

## Findings and changes

### 1. Level transitions

The four maps present in this NeuFate master are connected by the recovered
terminal records: START, BASMENT, POWER and POWER2. The transition table and
five transfer directions are already present in the submitted master.

This update improves map resolution before `loadboard()` is called. It now
checks the current working path, `bin/`, `game_dir`, and `game_dir/bin/`. This
matters because `loadboard()` calls `kopen4load()` directly rather than the
engine's `TCkopen4load()` helper, which is the function that normally applies
`game_dir`.

F1 diagnostics now include terminal state, slot and current level. State values
are:

| State | Meaning |
|---:|---|
| 0 | Not currently within a terminal |
| 1 | At a terminal; waiting for moving sprites/sequences to settle |
| 2 | Destination MAP is not available at the resolved paths |
| 3 | MAP opened during preflight but `loadboard()` failed |
| 4 | Transition completed |
| 5 | POWER2's same-level special terminal was reached; its original effect is not ported |

The original transition gate also counts floating sprites. NeuFate still has no
separate float-sprite list, so the current gate only checks moving sprites and
active sequences. The POWER2 same-level special terminal remains incomplete.

### 2. Enemy directional sprites

NeuFate's 52 directional base-tile IDs and its eight-way selection/mirroring
formula were compared directly with Fate-RE `src/fate/sprite_view.c`; the lists
match exactly. The selection runs on Build's `tsprite` list after `drawrooms()`
and before `drawmasks()`.

The actor movement source, `src/fate/sprite_path_motion.c`, explicitly sets an
actor's angle toward its current target while it moves. Thus an alerted enemy
which is pursuing the player will often face the player by design; this is not
necessarily evidence that the renderer is failing to select the directional
views.

For diagnosis, F1 now prints `rot <count> <base>><selected>`. When an enemy is
visible, `count` should be nonzero and `selected` should correspond to one of
the available views. The directional-selection harness exercises all eight
view indices and the mirror bit. The final visual result still requires a
runtime comparison, especially while circling an idle/unalerted enemy.

### 3. Player death

The current status path now consistently uses Fate's depleted-status sentinel:
health is set to `-1`, `f_player_dead` is latched, further status changes are
ignored, gameplay updates stop, and the game-over presentation is shown. Damage
continues to use the difficulty divisor and the original armor/health split.

The regression harness verifies lethal damage, the `-1` sentinel, prevention of
later healing after death, and armor damage arithmetic. The Windows runtime
still needs to confirm the presentation and every damage source.

### 4. Difficulty screen

The submitted master already contains the four-entry Fate difficulty screen:
EASY, MEDIUM, HARD and PREVIOUS MENU. The damage divisors are 4, 2 and 1.

A direct map command-line argument intentionally bypasses the presentation and
menu path. Use `NeuFate.exe -menu` to force the intro, front menu and difficulty
screen even when testing with a map argument. No map argument also enters the
normal presentation/menu path.

### 5. Crushers and hit dispatch

The master already contains the crusher bank, 64-byte packed record,
initialization, animation, shade changes, player/sprite crush checks and
restart pass. This update corrects a tag-dispatch mismatch discovered by
comparing `fate_dispatch_hit()` with Fate-RE `src/fate/dispatch_hit_event.c`:

- Sector hitags are compared as complete 16-bit values.
- Sprite hitags are compared by their low byte.
- A matching crusher sector (lotag 100–114) is sent through the crusher
  activation path; ordinary matched sectors use the normal sector activation.
- Direct Use follows Fate-RE `src/fate/player_activation_motion.c`: it activates
  a nearby sector directly only when the hitag low byte is zero. Crushers with
  linked hitags are triggered through the matching switch/sector event or
  their on-entry behavior, not by an invented direct-Use shortcut.

The board-specific `classify_sector_hit()` / `handle_board_sector_event()`
router is not completely reconstructed. The port currently uses the known
crusher lotag family as its classifier. This is a conservative adapter, not a
claim that every level-specific event is restored.

### 6. Goblin/troll corpse width

The horizontal widening on projectile death is present in Fate-RE
`src/fate/projectile_hit.c`: it doubles the corpse sprite's `xrepeat` as the
actor's health crosses zero. NeuFate retains this one-time behavior. The update
adds guards so an already-dead actor cannot be widened or have its death
sequence started again by a later collision or crusher pass.

Therefore, a horizontally wider corpse after a projectile kill is consistent
with the recovered original source. Whether the exact rendered width matches
the DOS demo still needs direct visual comparison; the source itself does not
support removing the X-repeat doubling.

## Regression checks run

The following local source-extraction harnesses compiled with host GCC in
GNU89 mode using `-Wall -Wextra -Werror` and passed:

- Terminal route harness: START ↔ BASMENT, START → POWER, POWER ↔ POWER2,
  per-level keys, movement/sequence gates, projectile cleanup and map preflight.
- Physics/items Round 2 harness: vertical movement states, inventory records,
  panel input and scaled rendering.
- Pickup harness: key, weapon, ammo and health pickup cases.
- Issue regression harness: eight directional views and mirror flags, player
  death, corpse one-time widening, exact sector/low-byte sprite tag dispatch,
  direct Use semantics, and the packed 64-byte crusher record layout.

The packed crusher layout harness substitutes host `int` for source `long`,
because Win32 `long` is 32-bit while LP64 host Linux `long` is 64-bit. This
layout test therefore models the intended i686/Win32 ABI; it is not a MinGW
build.

## Not verified here

- No complete `i686-w64-mingw32` build was run in this environment.
- No Windows gameplay session was available for visual/runtime validation.
- The F1 diagnostics are intended to identify whether a reported transition or
  directional-sprite failure is occurring at detection, list-blocking, map-open,
  or view-selection stage.

## Remaining porting gaps relevant to a playable Fate

1. The original float-sprite list and its transition gate.
2. Full `classify_sector_hit()` / board-specific sector-event scripts.
3. Sector panning, fall triggers, and proximity/float sprite updates.
4. Full inventory `item_groups[48]` combination/replacement, consumption, and
   world-targeted use.
5. The actor zone router (`route_sectors.c`, `sprite_navigation_data.c`); current
   actors use the recovered movement stepper and obstacle probes but do not
   have the complete original zone pathfinding.
6. Board modification persistence and save/restore across visits.
7. POWER2's same-level special terminal effect, full menus/options/help, and
   save/load/network features.

Do not remove the Build engine layer as part of removing Duke gameplay. The
Build engine provides the map, geometry, sprite, collision and rendering
services that the original Fate code itself uses. Remove Duke-only gameplay
modules only after confirming that no Fate or engine code still links to them.
