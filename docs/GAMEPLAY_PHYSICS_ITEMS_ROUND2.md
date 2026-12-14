# NeuFate gameplay port — physics and items round 2

This note documents the next source integration pass on the bob-restored
NeuFate baseline. The goal is a playable Fate port, not preservation of Duke
3D gameplay. Build/13Duke code remains only where it provides the low-level
map, collision, sprite, ART, palette, timing and rendering services required by
Fate.

## Source basis

Primary reference: the uploaded Fate-RE C restoration, especially:

- `src/fate/player_z_motion.c`
- `src/fate/player_pose_motion.c`
- `src/fate/sprite_interaction.c`
- `src/fate/record_lookups.c`
- `src/fate/adjust_player_status.c`
- `src/fate/inventory_panel_setup.c`
- `src/fate/inventory_panel_grid.c`
- `src/fate/inventory_panel_pickup.c`
- `src/fate/inventory_panel_drop.c`
- `src/fate/inventory_panel_render.c`
- `src/fate/inventory_panel_scroll.c`
- `src/fate/terminal_and_inventory_defaults.c`

The 129 `{icon_key, sprite_type}` records embedded in `Game/src/fate.c` were
extracted from the supplied original demo executable, whose SHA-256 is
`61df230ffb83629764f8c2656f068c6fbcfa17d5180eafb660504b6069a0906f`.
The lookup table starts at linear executable address `0x82c07`, with 31-byte
record stride. NeuFate uses the icon key to retrieve the original sprite type.

## Player vertical motion

`fate_update_vertical_motion()` is adapted from `player_z_motion.c`. It now
contains the recovered behaviors below:

- Standing eye target uses `floor_z - 0x2400 + (vertical_timer << 8)`.
- If that target is too close to the ceiling, the target moves to the midpoint
  between ceiling and floor.
- Jump lowers the target by `0x2000`; running jump lowers it by `0x4000`.
- Crouch raises the target by `0xc00`; running crouch raises it by `0x1800`.
- Falling acceleration adds `0x60`; target correction uses
  `((target - z) * 3) >> 5`.
- While a deferred vertical impulse is active, jump/crouch changes velocity by
  `0xc0` per input update, with running doubling the change, then applies the
  original quarter-damping and sign step.
- `lotag == 4` shallow-water sectors lower the target by `0x800` and apply the
  recovered current vector `(-0xc000, -0xc000)` through `clipmove` when the
  floor hit is not a sprite. The water timer runs down by three ticks per
  player update and wraps by adding 120.
- Z is integrated once per gameplay update. The full pose tail then applies
  `getzrange` floor clearance (`floor_z - 0x400`), ceiling clearance
  (`ceiling_z + 0x400`) and the packed sector-floor safety limit.
- Deferred hit X/Y impulses decay by one eighth, are cleared below `0x1000`,
  and control the deferred-motion flag.

The player update uses Build `clipmove`, `pushmove` and `getzrange`, because
those are the compatible geometry services supplied by the retained engine.
The weapon bob updater `fate_update_weapon_bob()` is unchanged from the
previous user-approved build. Its function-body SHA-256 remains
`e32341cb1e500d63b87b87d843dbce7a75ad35ec831ce062a142423873fc9ae8`.

### Still incomplete in player physics

Fate-RE's player motion operates on a full player sprite as well as X/Y/Z,
sector and angle arrays. NeuFate still stores a simplified player state and
does not maintain the original player sprite's velocity/cstat fields. The
`entry_hit_x/y` fields now have the correct deferred-decay consumer, but the
complete actor/hit sources that populate them are not yet integrated. The
original `vertical_clock` is currently represented by the port's engine
`totalclock`; exact timer-domain equivalence still needs an in-game timing
comparison. The recovered named water ambience asset is not present in the
supplied DOS demo package, so no replacement sound ID is guessed.

## Pickups and item records

`fate_collect_pickups_in_sector()` now matches the recovered
`sprite_interaction.c` scan shape:

- Iterates the current sector's sprites while caching the next-sector link
  before any removal.
- Ignores sprites with `cstat & 0x8000`.
- Uses `abs(dx) + abs(dy) < 512` and the recovered vertical midpoint test
  (`abs(player_z/256 - (sprite_z/256 - tile_height/2)) <= 55`).
- Records low-byte hitag values 1..15 in interaction state even for unknown
  items and full inventory.
- Handles health, armor, keys, status/effect items, weapon unlocks and ammo
  stock using the original tile IDs, sounds and TEXT.DAT message indices.
- For record-backed items, performs the original row-major scan of the 6x6
  inventory grid and keeps the world sprite when no free cell exists.

Health pickups call the adapted positive-status helper. The original
`adjust_player_status()` caps positive status at 999 tenths even though a new
board initializes the player to 1000 tenths; a full-health pickup is left in
the world when status is already 1000 or higher. Armor remains an uncapped
increment of 500 tenths, matching `sprite_interaction.c`.

## Inventory panel

The integrated minimal panel uses the original art and logical layout:

- Panel tile: `0x82d` at virtual coordinates `(61, 4)`.
- Cells: first cell `(84, 31)`, six columns at 31-pixel intervals and six rows
  at 32-pixel intervals.
- Empty/highlight/cursor tiles: `0x190`, `0x17c`, and `0x174`.
- Enter toggles the modal panel. Mouse movement supports 320x200 virtual
  coordinates at higher resolutions through fractional delta accumulation.
  Left mouse button picks up, drops or swaps an item. Arrows plus Space provide
  a keyboard fallback.
- Cell, held item and cursor clipping now scales from original 320x200
  coordinates to the active physical resolution. At 640x480, the clip bounds
  become `(120, 28, 506, 477)` rather than remaining at 320x200 pixel values.

### Inventory features not yet ported

The panel is not yet a complete inventory implementation. Fate-RE also
contains a 48-entry `item_groups` table and logic for group-based replacement,
combining, drop restoration, scrolling/occupied-row behavior and item use.
Those paths are still missing. NeuFate currently supports storage, mouse
pickup/drop/swap and keyboard movement, but items that need a recipe or a
world-targeted action may be collectible without being usable. This is the
next item-system priority before enemy AI.

## Test coverage added

The project now includes:

- `tools/port-tests/test_physics_items_round2.py`
  - Vertical standing, jump, running jump, crouch, ceiling midpoint, water
    current/timer, floor/ceiling clamps and deferred impulse decay.
  - Exact 129-record lookup, row-major inventory insertion and full-grid
    retention.
  - Inventory pickup/drop/swap behavior.
  - Inventory panel draw tiles and clip bounds at 320x200 and 640x480.
- `tools/port-tests/test_pickups_round2.py`
  - Compiles the actual pickup/lookup functions extracted from `fate.c`.
  - Tests keys, weapons, ammo, health gains/cap, record-backed items and full
    inventory behavior.
- `tools/port-tests/test_teleport_terminals.py`
  - Tests the existing supplied-board terminal links and persistence gates.

These host tests compile extracted C fragments with GCC in GNU89 mode and
`-Wall -Wextra -Werror`. They are focused behavioral tests, not a substitute
for a full i686 MinGW project build or in-game testing.

## Current validation result

The three in-project harnesses pass. The separate sound/text/projectile/weapon
smoke tests also pass:

- 25 `TEXT.DAT` records load.
- All 164 indexed `SOUNDS` archive entries remain within the archive bounds.
- Projectile trigger fragment tests pass.
- Weapon selection and primary/secondary attack fragment tests pass.

A full i686 MinGW build and in-game comparison have not been performed in this
environment; `i686-w64-mingw32-gcc` is unavailable here. The next local check
is `make clean && make`, followed by inventory/physics behavior in the Windows
build.

## Next priorities

1. Port the Fate item-group combination/replacement and held-item use logic.
2. Port inventory scrolling and occupied-row rendering so the full original
   panel behavior is represented.
3. Tighten player horizontal and vertical physics against runtime behavior,
   including player-sprite state and collision/deferred-hit producers.
4. Add sector panning, crushers, fall triggers and proximity/float sprite logic.
5. Then restore actor state and enemies, followed by projectile/actor damage.
