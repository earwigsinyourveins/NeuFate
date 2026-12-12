# Round 7: fist placement and real sound playback

Changed file: `Game/src/fate.c` (only).

## Fists were too low
Cause: the overlay used `rotatesprite(160<<16, 184<<16, ..., dastat 2)`, i.e. a
*centered* sprite at y=184, so about half of it was below the screen.
Fate does not do that. `draw_weapon_overlay.asm` calls
`rotatesprite(((phase>>8) + x - 16) << 16, (bob + y + 9) << 16, 0x10000, 0, tile,
-64, 0, 0x12, window)`. `dastat` bit 4 zeroes the ART hotspot, so (sx,sy) is the
sprite's **top-left** corner. The (x,y) pairs come from
`weapon_animation_tables.asm`, indexed by `tile - 1053`:

| tile | size | offset | drawn top-left | covers |
| --- | --- | --- | --- | --- |
| 1057 | 150x91 | (25,109) | (9,118) | x 9..159, y 118..209 |
| 1058 | 135x67 | (0,133) | (-16,142) | x -16..119, y 142..209 |
| 1059 | 86x40 | (12,160) | (-4,169) | x -4..82, y 169..209 |

(sizes read from TILES004.ART.) The animation is now the original state machine
from `weapon_animation.asm` (state 4): the tile advances one step whenever the
free-running clock has moved more than 6 ticks, then the weapon returns to its
ready tile (0 for fists: nothing drawn). The punch fires on the first frame.
Not ported: walking bob (`DS:0x12d84/0x12d88`).

## Sound did not work
Cause: the audio bridge only loaded `sounds/NNN.wav`, which does not exist.
The real archive is `bin/SOUNDS` (2,797,568 bytes) and it *is* decodable from
`load_sound_archive.asm` / `play_sound.asm`:
- last 0x1000 bytes = index; 164 entries x 12 bytes `{dword block, word length, word flags}`;
  sample offset = `block << 12`;
- samples are 8-bit unsigned mono, 11025 Hz (`[slot+0x34] = 0x2b11`), 16 voices.
All 164 entries were checked to be in bounds, and sample data is centered on 128.

`fate.c` now reads that archive directly (looks for `sounds`/`SOUNDS` in the
working directory), converts samples on first use to the mixer's device format
with linear interpolation, and plays them through SDL_mixer. It also ports
`audio_volume.c` (distance volume) and `audio_pan.asm` (pan), the "do not
restart if already playing" flag (bit 2), the loop flag (bit 0) and 16 voices.
Sounds with x=y=0 (melee) are non-positional, as in `play_sound.asm`.
No `sounds/` folder or WAV extraction is needed any more.

## Verified here
- Full MinGW cross-build links with no errors or warnings in `fate.c`.
- Host harness running the audio block against the real SOUNDS file: all 164
  samples load and play, byte counts and first sample match the archive,
  positional volume and loop flag behave as specified.
- Not run in-game (no Windows runtime available here): fist on-screen
  position, audible output, pan direction.

## Assumptions to check by ear / eye
- Positional volume uses `ksqrt(|dx|)`; the original passes the signed delta.
- Pan 0 is mapped to full left (`audio_pan.asm` returns 0..65535, 0x8000 = centre).
- Shade -64 is used as in the original (the engine clamps it to brightest).
