# Actor corpse width correction

## Symptom

Actor sprites became excessively wide after projectile kills. This affected all
actor templates because the scaling happened in the shared actor death path,
not in an individual monster definition.

## Source comparison

The current Fate-RE C restoration explicitly doubles the actor sprite's
`xrepeat` on a fatal projectile hit in `src/fate/projectile_hit.c`. Its blast
path also doubles `xrepeat` in `src/fate/sprite_blast.c`. NeuFate had ported
those operations in `fate_apply_projectile_hit()` and
`fate_actor_blast_kill()`. The crusher death path had a third actor-only
multiplier in `fate_crush_sprite()`.

The death ART sequences are already drawn as a prone pose (notably tiles
2477..2486 and 2772..2781). In the current NeuFate Build renderer, the extra
horizontal multiplier makes the resulting corpse frames look overstretched.

## Change

All actor death causes now call `fate_actor_adjust_corpse_width()`:

- projectile direct hit;
- projectile/explosion blast kill;
- crusher kill.

The default port setting leaves `xrepeat` at the actor template's normal value.
The death sequence, floor placement, collision disable, animation frames,
debris, and projectile explosion scaling are unchanged.

This is a deliberate visual correction to NeuFate and is **not byte-for-byte
behavioral parity** with the corresponding Fate-RE C multiplier. To restore
the recovered DOS widening for comparison, compile with:

```text
-DFATE_DOS_WIDEN_ACTOR_CORPSES=1
```

## Verification

`tools/port-tests/test_actor_corpse_width.py` extracts the exact helper from
`fate_actor.inc`, compiles it as GNU89 with warnings as errors, and verifies
both default behavior (22 remains 22) and DOS-compatible opt-in behavior
(22 becomes 44). It also checks that projectile, blast, and crusher death
paths all use the shared policy and that projectile explosion scaling remains
separate.

A full i686 MinGW build and in-game comparison still need to be run locally.
