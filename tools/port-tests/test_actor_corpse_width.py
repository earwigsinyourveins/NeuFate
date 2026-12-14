#!/usr/bin/env python3
"""Regression test for actor corpse width handling in NeuFate.

The recovered Fate-RE projectile/blast routines double actor xrepeat on death.
For this port, that multiplier is disabled by default because the existing
Fate death ART frames are already prone/wide and appear excessively stretched
when the DOS multiplier is applied by the current Build renderer. Define
FATE_DOS_WIDEN_ACTOR_CORPSES=1 to restore the recovered DOS scaling.
"""
from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[2]
ACTOR = (ROOT / "Game/src/fate_actor.inc").read_text(encoding="utf-8")
GAME = (ROOT / "Game/src/fate.c").read_text(encoding="utf-8")


def section(source: str, start: str, end: str) -> str:
    a = source.index(start)
    b = source.index(end, a)
    return source[a:b]


# Every actor-death route should pass through the same scaling policy.
projectile = section(
    ACTOR,
    "static int fate_apply_projectile_hit(",
    "static void fate_actor_blast_kill(",
)
blast = section(
    ACTOR,
    "static void fate_actor_blast_kill(",
    "static int fate_actor_projectile_hits_player(",
)
crusher = section(
    GAME,
    "static void fate_crush_sprite(",
    "static void fate_update_crushers(",
)
for name, body in (("projectile", projectile), ("blast", blast), ("crusher", crusher)):
    assert "fate_actor_adjust_corpse_width" in body, f"{name} death bypasses width policy"
    assert "xrepeat * 2" not in body and "xrepeat + sp->xrepeat" not in body, (
        f"{name} death still performs an unconditional width multiplier"
    )

# Keep the visual scale policy as authored in fate_actor.inc and compile/test
# both default port behavior and the opt-in DOS-compatible behavior.
macro_start = ACTOR.index("#ifndef FATE_DOS_WIDEN_ACTOR_CORPSES")
macro_end = ACTOR.index("\nstatic void fate_actor_kill_now", macro_start)
helper = ACTOR[macro_start:macro_end]


def run_helper(enable: bool, expected: int) -> None:
    harness = f'''#include <assert.h>\n\ntypedef struct {{ unsigned char xrepeat; }} spritetype;\n{helper}\nint main(void) {{\n    spritetype s;\n    s.xrepeat = 22;\n    fate_actor_adjust_corpse_width(&s);\n    assert(s.xrepeat == {expected});\n    return 0;\n}}\n'''
    with tempfile.TemporaryDirectory() as td:
        src = Path(td) / "test.c"
        exe = Path(td) / "test"
        src.write_text(harness, encoding="utf-8")
        cmd = ["gcc", "-std=gnu89", "-Wall", "-Wextra", "-Werror", str(src), "-o", str(exe)]
        if enable:
            cmd.insert(1, "-DFATE_DOS_WIDEN_ACTOR_CORPSES=1")
        subprocess.run(cmd, check=True)
        subprocess.run([str(exe)], check=True)


run_helper(enable=False, expected=22)
run_helper(enable=True, expected=44)

# Projectile explosion scaling is a separate effect and remains untouched.
sequence_start = section(
    GAME,
    "static void fate_start_sequence(",
    "static void fate_advance_sequences(",
)
assert "sp->xrepeat *= 2; sp->yrepeat *= 2;" in sequence_start

print("actor corpse width tests passed (default no-widen; DOS widening opt-in)")
