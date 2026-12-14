# F8 God Mode Patch

## Behavior

Press **F8** during gameplay to toggle Fate god mode. The game displays `GOD MODE ON` or `GOD MODE OFF` for three seconds.

When enabled, negative player-status adjustments are ignored. The guard is in `fate_adjust_status_value()`, the shared Fate damage/status path. In the current NeuFate source, this is where damage from actor attacks, enemy projectiles, sprite blasts, and crusher impacts is applied. Health and armor are both protected. Positive status changes and ordinary movement/knockback are not changed.

God mode is not a resurrection cheat: toggling it after the player has entered the dead state does not restore health or resume gameplay. The static flag starts disabled on a fresh process.

## Source comparison notes

The matching Fate-RE C source in the supplied archive does not currently contain a recovered F8 god-mode handler or a named god-mode state. This patch therefore implements the behavior requested by the user (F8 as reported for the original DOS game) in NeuFate's active Fate input loop. The legacy Duke `game.c` F8 handler toggles Duke's FTA quote display, but `game.c` delegates startup/gameplay to `fate_main()`, so that Duke handler is not the active Fate gameplay input path.

## Files changed

- `Game/src/fate.c`
  - Adds `f_god_mode` state.
  - Adds `fate_toggle_god_mode()` for toggling and user feedback.
  - Consumes `sc_F8` in the active Fate main loop.
  - Ignores negative status changes while god mode is enabled.
  - Adds F8 to the command-line usage key summary.
- `tools/port-tests/test_god_mode.py`
  - Tests on/off toggling and notification.
  - Verifies health and armor do not change under damage while enabled.
  - Verifies damage resumes after disabling god mode.
  - Verifies normal lethal damage still enters the dead state and god mode does not resurrect.

## Verification

Run from the NeuFate project root:

```sh
python tools/port-tests/test_god_mode.py
```

The test compiles extracted production functions using GCC in GNU89 mode with `-Wall -Wextra -Werror` and runs the checks.

A full i686 MinGW build and in-game test are still required.
