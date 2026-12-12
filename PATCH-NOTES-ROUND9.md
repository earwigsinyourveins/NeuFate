# Round 9: sprite collision, ESC menu, HUD values

Changed file: `Game/src/fate.c` (only).

## 1. Barrels / wooden door had no collision
Cause: Fate's engine is the 1995 Build snapshot, where `cliptype 0` simply
meant "blocking sprites (cstat bit 0) and walls stop you". 13Duke's newer
engine reads that argument as `(spritemask << 16) | wallmask`, so the literal 0
the port passed made **no sprite solid at all** (clipmove, pushmove, getzrange).
Every such call now uses `FATE_CLIP` = `CLIPMASK0` (wall bit 1, sprite bit 1).
Effects: the wooden door sprite (START sprite 44, cstat 0x111) blocks until you
punch it down; barrels (tile 1362, cstat 0x101, lotag low byte 100) block,
get pushed at half your speed (`move_listed_sprite`), and `getzrange` now sees
their tops so you can jump onto them. Checked against START.MAP: 12 barrels
(tile 1362) + 1 crate (tile 587) carry tag 100 and cstat 0x101.

## 2. ESC
ESC now opens the menu in-game and ESC again resumes, as in Fate. This uses
the original's in-game record set (`main_menu_records.asm`): NEW GAME, LOAD,
SAVE, VIEW INTRO greyed; OPTIONS, HELP, BACK TO GAME, QUIT enabled. Selecting
BACK TO GAME resumes; QUIT asks "YES INDEED / NO ACTUALLY" (defaults to NO so a
stray Enter cannot quit). The game is paused while the menu is open (the clock
is re-synced on resume). OPTIONS and HELP do nothing yet (submenus not ported).
The pre-game front menu is unchanged (ESC there still exits).

## 3. HUD values
`status_panel.asm` is now ported: panel tiles 0x828/0x82c, four number fields
with the original ART digit glyphs (`'0'..'9' + 0x7c9`) and the three key icons.
- (284,17) armor = left_tenths/10 (starts 0)
- (284,35) health = right_tenths/10 (starts 1000 -> **100**, from board_setup)
- (27,17) effect counter (DS:0x225d, starts 0)
- (27,35) stock of the selected weapon (fists = 1, from actor_initial_state)
- key icons appear when owned (the START hook gives you the right key)
The numbers are real state but nothing changes them yet: there are no enemies,
pickups or damage until the actor system is ported (`status_update.asm`'s
damage rule, where armor absorbs half, is documented there and is next).

## Assumptions
- Digit advance is tile width + 1 (the original uses an unrecovered DS table).
- Original dastat 0x82/0x92 are drawn as 0x02/0x12 (bit 0x80 queues redraws in
  this engine).
- The melee hitscan still uses CLIPMASK1 (hitscan-blocking sprites/walls).
