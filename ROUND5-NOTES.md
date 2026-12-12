NeuFate Round 5 — Fate menu glyphs and status-panel artwork
============================================================

Overlay path:
  NeuFate/Game/src/fate.c

Changes:
- Replaces Duke bitmap-font menu text with original Fate ART glyph tiles,
  using the character-to-tile mapping recovered in Fate-RE's
  src/fate/menu_glyph_tile.asm.
- Restores the original main-menu entry list and enabled/disabled states
  from src/fate/main_menu_records.asm:
  NEW GAME, OPTIONS, LOAD GAME, SAVE GAME, HELP, VIEW INTRO,
  BACK TO GAME, QUIT.
- Draws the two original status-panel frame tiles at the coordinates
  recovered from src/fate/status_panel.asm: tile 0x828 at (5,4) and
  tile 0x82c at (262,4), in 320x200 logical coordinates.

Important limitations:
- The original menu's layout/animation/selection-marker state tables are
  not yet ported, so this is a closer tile-font/menu-data port, not a
  bit-exact recreation of every animated menu element.
- The status panel's original numeric and icon fields depend on DOS state
  variables (health/inventory/status arrays) not yet implemented in the
  current Fate game layer. This patch restores the authentic panel artwork
  only; it does not fabricate health, ammo, or inventory values.
- No Windows executable was built or runtime-tested in this environment.
  Rebuild with the project's MinGW32 toolchain and report any compiler
  diagnostics or screenshots.

Apply by extracting over the existing NeuFate source tree. This is an
incremental overlay for Round 4, not a replacement for the earlier patches.
