# NeuFate gameplay integration — Round 2 overlay

Apply this overlay on top of the previously supplied `NeuFate_Fate_Gameplay_Round1_BobRestored.zip` baseline (or the matching source tree).

## Included

- `Game/src/fate.c`: Fate-derived vertical motion, deferred-impulse decay, pickup/inventory collection and rendering corrections.
- `FATE-PORT.md`: refreshed project status and priority order.
- `docs/GAMEPLAY_PHYSICS_ITEMS_ROUND2.md`: detailed source comparison, implementation notes, limitations and verification record.
- `tools/port-tests/test_physics_items_round2.py`: extracted-source tests for vertical physics, inventory records, panel interaction and resolution-scaled drawing.
- `tools/port-tests/test_pickups_round2.py`: extracted-source tests for status/key/weapon/ammo and record-backed pickups.
- `tools/port-tests/test_teleport_terminals.py`: refreshed regression harness for the already-integrated terminal network.

## Preserved baseline behavior

The accepted `fate_update_weapon_bob()` function is byte-for-byte unchanged from the bob-restored baseline. Its body SHA-256 is:

`e32341cb1e500d63b87b87d843dbce7a75ad35ec831ce062a142423873fc9ae8`

The existing terminal network, weapon switching, dual fist attacks, projectile bridge, original sound archive path and text records are retained.

## Remaining limitations

- The 6x6 inventory supports storage and basic move/pickup/drop/swap. Fate-RE's full `item_groups[48]` recipe/replacement algorithm, item consumption, world-targeted use and all scrolling/occupied-row behavior are not yet integrated.
- Player movement still uses Build collision services and a simplified port-side player state. Full original player-sprite state, actor collision producers and the complete deferred-hit source path are incomplete.
- Sector mechanics such as panning, crushers, falling triggers and proximity/float-sprite logic remain incomplete.
- Enemy actor AI, health/damage/death and projectile/fist actor damage are still outstanding.

## Tests performed

The following in-project host tests passed with GNU89 / `-Wall -Wextra -Werror` on extracted C fragments:

- `test_physics_items_round2.py`
- `test_pickups_round2.py`
- `test_teleport_terminals.py`

Additional regression tests passed for TEXT.DAT (25 records), all 164 indexed SOUNDS entries, projectile trigger fragments, and weapon switching/dual attack fragments.

A full i686 MinGW build and in-game test were not performed in this environment. Run `make clean && make` with the project's Windows cross-compiler, then test movement, jump/crouch/water, pickups, inventory display, and existing terminal links.
