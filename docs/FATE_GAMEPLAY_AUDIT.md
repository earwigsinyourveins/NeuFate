# Fate-RE → NeuFate gameplay audit

Audit basis: uploaded `NeuFate-main.zip` and `Fate-RE-main (2).zip`. The source
references below are paths within the Fate-RE archive unless marked NeuFate.

## Architecture decision

NeuFate's default `FATE_PORT` path already bypasses Duke's game/menu/CON path.
Keep the Build engine and SDL platform code: Fate is a Build-engine game, and
those engine services are needed for map loading, ART, indexed rendering,
sector/wall/sprite storage, collision and animation. Strip Duke gameplay only
when its dependencies are no longer used; do not remove shared engine code.

## Gameplay matrix

| Fate subsystem | Fate-RE reference | NeuFate status | Remaining accuracy issue |
|---|---|---|---|
| Startup and map selection | `main.c`, `select_map.c`, `level_name_defaults.asm` | Ported | Full original startup options are not all wired. |
| Timer/update cadence | `game_loop.c`, `gameplay_update.c` | Ported | Needs Windows runtime timing validation. |
| Player horizontal motion | `player_motion_entry.c`, `player_horizontal_motion.c`, `docs/GAMEPLAY.md` | Adapted | Mouse scaling and some input bindings remain assumptions. |
| Vertical motion | `player_vertical_motion.c`, `player_vertical_input_fields.c` | Adapted | Damage/knockback/defer-mode branch missing. |
| Collision and pushing | `player_motion_entry.c`, `moving_sprite_physics.c`, `move_listed_sprite.c` | Adapted | Engine clip semantics are translated; compare in-game edge cases. |
| Object sequences | `start_sequence.c`, `advance_sequences.c`, `init_object_sequences.c` | Ported | Confirm all debris/template and collision corner cases in runtime. |
| Door/lift activation | `sector_activation.asm`, `board_setup.asm` | Partial | Crushing, full sector action coverage and actor proximity are missing. |
| Direct pickups | `sprite_interaction.c` | Partial | Full 6x6 inventory and lookup table not ported. |
| Keys/health/armor/ammo | `sprite_interaction.c` | Partial | Mapped item types are available; unhandled items remain in-world. |
| Fist and weapon animation | `weapon_animation.c`, `level_animation_data.c`, `player_weapon_tail.c` | Adapted | The basic frame tables/selection exist; actor-side secondary fist semantics are missing. |
| Weapon projectile sprites | `player_projectile.c`, `projectile_update.c` | Partial | No full enemy damage/actor hit integration. |
| Actor AI and health | `actor_common.c`, `actor_dispatch.c`, `actor_profile_*`, `board_actor_configuration.c` | Missing | Major gameplay blocker; requires actor restoration and state tables. |
| Audio | `sound_playback_*.c`, `load_sound_archive.asm` | Adapted | Positional attenuation/priority/slot behavior deserves DOS comparison. |
| Text messages | `text_selection.c`, `TEXT.DAT` | Partial | Some selection/menu message paths are absent. |
| START hook | `start_hook.c`, `docs/START-HOOK.md` | Partial | Depends on all called sector/actor actions being complete. |
| Teleport terminals | `teleport_terminals.c`, `terminal_and_inventory_defaults.c`, `gameplay_update.c` | **Newly ported** | POWER2 special case not recovered; no `float_sprite_count` equivalent. |
| Sector teleport links | `resolve_teleport_destination.c`, `teleport_sprite.c` | Missing | This is distinct from the board terminal network ported in this pass. |
| Sector panning/fall/crushers | `update_sector_panning.c`, `update_fall_triggers.c`, `crush_*` | Missing/partial | Needed for some level mechanics. |
| Board persistence | `save_level_modifications.c`, `restore_level_modifications.c`, `save_board_sprites.c` | Missing | Revisiting a board currently reloads its original MAP. |
| Save/load | `save_*`, `saveio.h` | Missing | Not yet a complete playable-session feature. |

## Exact terminal data now in NeuFate

The 26×6 table is copied from `src/fate/terminal_and_inventory_defaults.c`.
For the four maps included in the uploaded NeuFate archive, the live routes are:

| Current map | Terminal X/Y | Destination map | Destination X/Y | Entry angle |
|---|---:|---|---:|---:|
| START | 12544 / 36736 | BASMENT | -2176 / 896 | 1018 |
| START | 6080 / 26176 | POWER | -14039 / 13239 | 880 |
| BASMENT | -2176 / 2432 | START | 12576 / 38272 | 1052 |
| POWER | -3328 / 14336 | POWER2 | -39680 / 6144 | 512 |
| POWER2 | -40448 / 6144 | POWER | -960 / 14336 | 512 |

The POWER2 record at (30459, -22010) points to a same-level special-case path.
Fate-RE calls `apply_terminal_special_case()` there, but no C implementation
was present in the uploaded source tree. NeuFate does not invent the effect.

## Actor-system integration boundary

The recovered C sources most relevant to the next gameplay milestone are:

- `actor_common.c`: shared actor update, health/damage/death and alternate fist
  handling.
- `actor_dispatch.c`: actor mode/profile dispatch.
- `actor_profile_one_mode_one.c`, `actor_profile_two_mode_one.c`: C profile
  animation/behavior leaves.
- `actor_profile_one_mode_two.c`, `actor_profile_two_mode_two.c`: C shooting
  leaves.
- `restore_board_actor_sprites.c`: rebuilds actors from board configuration.
- `board_actor_configuration.c` and `board_actor_direct.c`: per-board actor
  initialization data.
- `player_projectile.c`, `projectile_update.c`, `projectile_hit.c`: projectile
  creation, movement and hit resolution.

This is not a simple file-copy operation. `actor_common.c` expects arrays such
as `actor_kind`, `actor_health[501]`, `actor_sprite`, `actor_recovery_counter`,
`actor_mode`, `actor_profile`, and level/sector state. `actor_dispatch.c` calls
mode handlers that are still assembly in the reconstruction. Actor restoration
also depends on a substantial per-board configuration dataset. NeuFate needs a
matching game-state model and explicit adapters for sprite insertion, movement,
visibility, sounds and sequences before these routines can work.

## Source policy for the port

- Use Fate-RE C and its comments as the behavioral reference.
- Keep the Build engine as an engine dependency, not as the game identity.
- Port high-level semantics into the NeuFate game state; do not drag Watcom
  register pragmas into MinGW code.
- Do not invent missing lookup tables or actor states. Record them as gaps.
- Validate each port with source-derived tests, then the user's i686 MinGW build,
  then an in-game comparison against the DOS behavior.
