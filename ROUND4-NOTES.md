# NeuFate Round 4 — presentation corrections

Apply this overlay over the NeuFate project root, preserving paths.

## Changes in Game/src/fate.c

- Intro cards now use the Build 320x200 logical center (160,100), rather than
  physical `xdim/2`, `ydim/2` coordinates. This prevents the image being
  positioned outside the visible area at resolutions above 320x200.
- Intro waits now yield through `_idle()` while sampling the timer and SDL
  events, avoiding a tight busy loop.
- The first recovered intro card has a 14-second duration (the source
  `presentation_tables.asm` value is 14; `dispatch_ticks()` converts one unit
  to 120 timer ticks). The full 15-card sequence is intentionally lengthy.
  Any supported presentation key skips the current card/sequence.
- The menu background now uses original Fate menu-frame tile 0x81f, identified
  in `draw_menu_frame.asm`, instead of intro/title tile 0x838.
- Removed the misleading debug coordinate text from the normal gameplay
  render. The F1 diagnostic overlay remains. The real original status/HUD
  panel is NOT implemented yet because it depends on original status,
  inventory, weapon and player-state structures that have not been ported.

## Important limitations

This is a targeted correction, not a complete port of the original frontend.
Menu navigation/text is still a functional placeholder; it does not yet
reproduce Fate's original animated menu entries, glyph rendering, submenus,
selection marker, or options hierarchy. The original HUD is still outstanding.
The original recovered assembly modules are source references, not drop-in C
implementations; they reference original executable addresses and global
memory layouts.

No Windows executable was built or runtime-tested in this environment.
