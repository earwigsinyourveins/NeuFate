#!/usr/bin/env python3
"""Static/data regression tests for Fate-style cross-level persistence.

These tests do not replace a Windows runtime test. They verify the source
contracts that are easy to regress: exact terminal coordinates, MOD map
selection, board-owned state retention, and the known-good weapon bob.
"""
from __future__ import annotations

import hashlib
import re
import struct
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
FATE_C = (ROOT / "Game/src/fate.c").read_text(encoding="utf-8")
ACTOR_C = (ROOT / "Game/src/fate_actor.inc").read_text(encoding="utf-8")


def function_body(source: str, signature: str) -> str:
    start = source.index(signature)
    opening = source.index("{", start)
    depth = 0
    for pos in range(opening, len(source)):
        if source[pos] == "{":
            depth += 1
        elif source[pos] == "}":
            depth -= 1
            if depth == 0:
                return source[start:pos + 1]
    raise AssertionError(f"unterminated function: {signature}")


def point_in_polygon(x: int, y: int, points: list[tuple[int, int]]) -> bool:
    inside = False
    j = len(points) - 1
    for i, (xi, yi) in enumerate(points):
        xj, yj = points[j]
        if (yi > y) != (yj > y):
            cross_x = (xj - xi) * (y - yi) / (yj - yi) + xi
            if x < cross_x:
                inside = not inside
        j = i
    return inside


def read_build_map(path: Path):
    data = path.read_bytes()
    off = 0
    version, = struct.unpack_from("<i", data, off); off += 4
    if version != 7:
        raise AssertionError(f"{path.name}: expected Build map v7, got {version}")
    off += 12  # start x/y/z
    off += 4   # start angle/sector
    nsec, = struct.unpack_from("<h", data, off); off += 2
    sectors = []
    for _ in range(nsec):
        wp, wn = struct.unpack_from("<hh", data, off)
        sectors.append((wp, wn))
        off += 40
    nwal, = struct.unpack_from("<h", data, off); off += 2
    walls = []
    for _ in range(nwal):
        wx, wy = struct.unpack_from("<ii", data, off)
        p2, = struct.unpack_from("<h", data, off + 8)
        walls.append((wx, wy, p2))
        off += 32
    return sectors, walls


def point_in_map(path: Path, x: int, y: int) -> bool:
    sectors, walls = read_build_map(path)
    for wp, wn in sectors:
        polygon = [(walls[i][0], walls[i][1]) for i in range(wp, wp + wn)]
        if len(polygon) >= 3 and point_in_polygon(x, y, polygon):
            return True
    return False


class LevelStatePersistenceTests(unittest.TestCase):
    def test_terminal_trigger_matches_original_radius_and_projectile_order(self):
        body = function_body(FATE_C, "static int fate_check_teleport_terminals(void)")
        self.assertIn("if (dx >= 256 || dy >= 256) continue;", body)
        self.assertLess(body.index("while (f_projectile_count > 0)"),
                        body.index("if (f_movecount + f_seqcount != 0)"))

    def test_visited_levels_load_mod_instead_of_resurrecting_map(self):
        helper = function_body(FATE_C, "static int fate_level_map_filename(")
        transition = function_body(FATE_C, "static int fate_check_teleport_terminals(void)")
        self.assertIn('strcat(candidate, ".MOD")', helper)
        self.assertIn("f_level_modified[new_level] != 0", transition)
        self.assertIn("saveboard(savefile", transition)
        self.assertIn("f_level_modified[old_level] = 1", transition)
        self.assertIn("SAVED LEVEL FILE IS MISSING", transition)

    def test_sliding_door_registration_center_is_preserved_per_level(self):
        register = function_body(FATE_C, "static void fate_register_doors(void)")
        save = function_body(FATE_C, "static void fate_save_level_system_state(int level)")
        self.assertIn("f_level_door_x[f_level][j]", register)
        self.assertIn("f_level_door_y[f_level][j]", register)
        self.assertIn("f_level_door_x[level][i] = f_door_x[i]", save)
        self.assertIn("f_level_door_y[level][i] = f_door_y[i]", save)

    def test_active_animations_are_committed_to_goal_before_mod_save(self):
        finish = function_body(FATE_C, "static void fate_finish_animations_for_level_save(")
        rollback = function_body(FATE_C, "static void fate_restore_animations_after_save_failure(")
        transition = function_body(FATE_C, "static int fate_check_teleport_terminals(void)")
        self.assertIn("*f_animptr[i] = f_animgoal[i]", finish)
        self.assertIn("saved_values[i] = *f_animptr[i]", finish)
        self.assertIn("if (f_animptr[i]) *f_animptr[i] = saved_values[i]", rollback)
        self.assertLess(transition.index("fate_finish_animations_for_level_save"),
                        transition.index("saveboard(savefile"))
        self.assertLess(transition.index("saveboard(savefile"),
                        transition.index("f_animcnt = 0"))
        self.assertNotIn("fate_restore_level_animations", transition)
        # Fate-RE's reconstruction maps these globals to animateptr/animategoal.
        fatere = Path("/mnt/data/work_fatere5/Fate-RE-main/src/fate/save_board_sprites.c")
        if fatere.exists():
            ref = fatere.read_text(encoding="utf-8")
            self.assertIn("*restore_addresses[actor] = restore_values[actor]", ref)

    def test_automatic_doors_consider_nearby_actors(self):
        update = function_body(FATE_C, "static void fate_update_doors(void)")
        helper = function_body(ACTOR_C, "static int fate_actor_near_position(long x, long y, int board)")
        self.assertIn("fate_actor_near_position(f_door_x[i], f_door_y[i], f_level)", update)
        self.assertIn("A->board != board", helper)
        self.assertIn("sp->statnum >= MAXSTATUS", helper)
        self.assertIn("dx < 1500 && dy < 1500", helper)

    def test_terminal_diagnostics_report_actual_position_and_pad(self):
        overlay = function_body(FATE_C, "static void fate_render(")
        transition = function_body(FATE_C, "static int fate_check_teleport_terminals(void)")
        self.assertIn('"P %ld,%ld PAD %ld,%ld"', overlay)
        self.assertIn('"TO L%d %ld,%ld"', overlay)
        self.assertIn("f_terminal_diag_x = terminal->x", transition)
        self.assertIn("f_terminal_diag_dest_x = terminal->destination_x", transition)

    def test_actor_runtime_and_sprite_are_saved_then_reinserted(self):
        save = function_body(ACTOR_C, "static void fate_actor_save_board(int board)")
        load = function_body(ACTOR_C, "static void fate_actor_load_board(int board)")
        self.assertIn("f_saved_actors[board][slot] = *A", save)
        self.assertIn("f_saved_actor_sprites[board][slot] = sprite[old_sprite]", save)
        self.assertIn("f_sprmap[old_sprite] == slot", save)
        self.assertIn("deletesprite((short)old_sprite)", save)
        self.assertIn("insertsprite(sect, sp->statnum)", load)
        self.assertIn("f_sprmap[n] = (short)d->slot", load)

    def test_picked_items_and_moved_world_sprites_are_written_to_mod(self):
        # The transition path saves the live Build map after actor sprites are
        # detached. Pickups removed from the live sprite list therefore do not
        # reappear from the original MAP when this .MOD is loaded again.
        transition = function_body(FATE_C, "static int fate_check_teleport_terminals(void)")
        self.assertLess(transition.index("fate_actor_save_board(old_level)"),
                        transition.index("saveboard(savefile"))
        self.assertIn("fate_level_map_filename(new_level, f_level_modified[new_level] != 0", transition)

    def test_supported_arrival_points_are_in_destination_maps(self):
        cases = [
            ("BASMENT.MAP", -2176, 896),
            ("START.MAP", 12576, 38272),
            ("POWER.MAP", -14039, 13239),
            ("POWER2.MAP", -39680, 6144),
        ]
        for name, x, y in cases:
            path = ROOT / "bin" / name
            self.assertTrue(path.exists(), f"missing map asset {path}")
            self.assertTrue(point_in_map(path, x, y), f"arrival ({x},{y}) outside {name}")

    def test_arrival_points_are_outside_terminal_trigger_radius(self):
        # These are the terminal rows from Fate-RE terminal_and_inventory_defaults.c.
        # The destination arrival is intentionally distinct from the return pad.
        cases = [
            ((-2176, 896), [(-2176, 2432)]),
            ((12576, 38272), [(12544, 36736), (6080, 26176)]),
            ((-14039, 13239), [(-3328, 14336)]),
            ((-39680, 6144), [(-40448, 6144)]),
        ]
        for arrival, terminals in cases:
            for terminal in terminals:
                dx = abs(arrival[0] - terminal[0])
                dy = abs(arrival[1] - terminal[1])
                self.assertTrue(dx >= 256 or dy >= 256,
                                f"arrival {arrival} overlaps terminal {terminal}")

    def test_projectile_kill_widening_is_idempotent_and_matches_reference(self):
        body = function_body(ACTOR_C, "static int fate_apply_projectile_hit(short target, short projectile)")
        self.assertIn("if (A->kind == 3 || A->health <= 0) return 1", body)
        self.assertIn("sp->xrepeat = (unsigned char)(sp->xrepeat * 2)", body)
        # Fate-RE projectile_hit.c explicitly doubles xrepeat once on a fatal
        # hit to widen the actor for its death sequence; this test pins the
        # port's one-time equivalent without requiring the reference checkout.
        self.assertIn("death sequence", body)

    def test_approved_weapon_bob_is_unchanged(self):
        body = function_body(FATE_C, "static void fate_update_weapon_bob(void)")
        digest = hashlib.sha256(body.encode()).hexdigest()
        self.assertEqual(digest,
                         "e32341cb1e500d63b87b87d843dbce7a75ad35ec831ce062a142423873fc9ae8")


if __name__ == "__main__":
    unittest.main(verbosity=2)
