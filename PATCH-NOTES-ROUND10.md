# Round 10: menu lettering fixed to the original, barrel/door debris

Changed files: `Game/src/fate.c`, `Game/src/fate.h`, `Game/src/fate_seq.c`.

## Menu lettering
The port drew each letter *centred* (so ART hotspots applied: C, G, M, T, W, X
carry non-zero offsets and floated) and ~6 px too high, with an invented
spacing. The original (`draw_menu_text.asm`, `draw_menu_entries.asm`,
`draw_menu_frame.asm`) was ported, using values read straight out of
`FATE.EXE` (DS = file offset 0x9b600 + ds_offset; verified against the menu
record bytes):

| | size 0 | size 1 | size 2 |
| --- | --- | --- | --- |
| zoom | 0x10000 | 0x10000 | 0x8000 |
| glyph advance (DS 0x12df4) | 8 | **13** | 8 |
| line spacing (DS 0x12e0c) | 10 | **16** | 8 |

Main-menu records all use size 1. Details now matching the original:
- glyphs drawn with `dastat 0x12`: top-left anchored, ART offsets ignored,
  constant advance 13; letters use tile `ch + 0x7c4`, digits `ch + 0x7c9`;
- each entry centred at x=160 (`len * 13 >> 1`), first entry at y=100, 16 apart;
- **disabled entries are not drawn at all** (the original skips them) instead
  of being greyed; selected entry shade -1, others 8;
- three layers cover the whole screen (title 0x81f at y=0, panel 0x820 at
  y=75, overlay 0x822 or 0x832 for the quit confirmation), so no 3D view
  shows behind the menu;
- the `>` marker is gone. In the demo's ART the animated marker tiles
  0x824/0x825 are empty, so shade is the only selection cue.
HUD digits now use the real advance of 8 (was tile width + 1).
Not placed: the "MAIN MENU" / confirm captions (position not recovered).

## Debris
`start_sequence` now spawns real pieces. The 89-entry template table
(`interaction_sprite_templates.asm`) was generated into `fate_seq.c`; the
spawn (`spawn_template_sprite.c`), Build `movesprite()` (`move_sprite.asm`,
13Duke does not export one) and the scatter logic (random offset, random
velocities, "remove when settled" flag, queued as a moving sprite) are ported.
Punching a barrel now sends ~12 pieces flying; the cell door sheds pieces too.
Verified: all 328 debris slots in the sequence table reference valid
templates; barrel seq 50 spawns 12 moving pieces, door seq 29 spawns 11.
`rand()` call order is unchanged, so the stream stays aligned.

## Still open
Actors/AI, damage and pickups (health/armor stay at 100/0), OPTIONS/HELP
submenus, menu captions, wall switch lotag 7, impact-tile effects.
