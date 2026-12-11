NeuFate / Fate frontend integration — Round 3

This patch is cumulative with the Round 2 palette, ART validation, SDL pitch,
timer and input fixes. It preserves the NeuFate project directory structure.

Changed files in this patch:
- Game/src/fate.c: recovered intro card sequence, functional first-pass menu,
  simple live status strip, and frontend flow for no-argument startup.
- FATE-PORT.md: records what is integrated and what remains provisional.
- Engine/src/engine.c: Round 2 Fate TABLES.DAT layout and palette support.
- Engine/src/engine_protos.h: Round 2 declarations.
- Engine/src/sdl_driver.c: Round 2 SDL surface/palette fixes.

Startup behavior:
- `13duke.exe` -> intro cards -> menu -> START.MAP.
- `13duke.exe start` (or another recognized map) -> direct map load, bypassing
  intro/menu for development and regression testing.
- Menu keys: Up/Down, Enter/Space; Escape exits.

The intro slide tile IDs and durations are copied from the reconstructed
Fate-RE presentation_tables.asm and dispatch_timing.c. The menu captions and
enabled choices are based on main_menu_captions.asm and main_menu_records.asm.
This is not yet the full original menu state machine or animated 3D intro.
The status strip intentionally displays only map/sector/position; original
health/inventory/weapon HUD state is not ported yet.

Verification: `Game/src/fate.c` passed a host GCC `-std=gnu89 -fsyntax-only`
parse using small compatibility stubs for Windows-only headers. The recovered
presentation constants were cross-checked against the Fate-RE source, and the
uploaded ART archives confirm tiles 200..214 exist in TILES000.ART and title
tile 2104 exists in TILES008.ART at 320x200. A Windows MinGW build and in-game
visual test could not be run because the i686-w64-mingw32 toolchain is
unavailable in this environment.
