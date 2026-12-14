#!/usr/bin/env python3
"""Host-side behavioral tests for NeuFate's Round 2 physics/item bridge.

These tests compile the exact C functions extracted from Game/src/fate.c with
small deterministic Build/SDL-independent stubs. They do not replace a full
MinGW build or in-game testing.
"""
from pathlib import Path
import subprocess
import tempfile
import re

ROOT = Path(__file__).resolve().parents[2]
SRC = (ROOT / "Game/src/fate.c").read_text(encoding="utf-8")


def extract_function(source: str, signature: str) -> str:
    start = source.index(signature)
    brace = source.index("{", start)
    depth = 0
    in_string = in_char = escaped = line_comment = block_comment = False
    i = brace
    while i < len(source):
        c = source[i]
        n = source[i + 1] if i + 1 < len(source) else ""
        if line_comment:
            if c == "\n": line_comment = False
        elif block_comment:
            if c == "*" and n == "/": block_comment = False; i += 1
        elif in_string:
            if escaped: escaped = False
            elif c == "\\": escaped = True
            elif c == '"': in_string = False
        elif in_char:
            if escaped: escaped = False
            elif c == "\\": escaped = True
            elif c == "'": in_char = False
        else:
            if c == "/" and n == "/": line_comment = True; i += 1
            elif c == "/" and n == "*": block_comment = True; i += 1
            elif c == '"': in_string = True
            elif c == "'": in_char = True
            elif c == "{": depth += 1
            elif c == "}":
                depth -= 1
                if depth == 0: return source[start:i + 1]
        i += 1
    raise RuntimeError(f"unterminated function: {signature}")


def compile_and_run(name: str, code: str) -> None:
    with tempfile.TemporaryDirectory(prefix=f"neufate-{name}-") as td:
        cfile = Path(td) / f"{name}.c"
        exe = Path(td) / name
        cfile.write_text(code, encoding="utf-8")
        subprocess.run([
            "gcc", "-std=gnu89", "-Wall", "-Wextra", "-Werror",
            "-Wno-unused-function", "-o", str(exe), str(cfile)
        ], check=True)
        subprocess.run([str(exe)], check=True)


vertical = extract_function(SRC, "static void fate_update_vertical_motion(")
vertical_harness = r'''#include <stdio.h>
#include <stdlib.h>
#define FATE_TPS 3
#define FATE_CLIP 0
static long totalclock;
static int numsectors = 1;
static struct { short lotag; long floorz; } sector[1];
static long f_x, f_y, f_z, f_vz, f_vertical_until;
static short f_sect, f_vertical_timer, f_vertical_water_timer;
static short f_defer_mode_change, f_force_attack_frame;
static long f_entry_hit_x, f_entry_hit_y;
static int clipmove_count;
static long clipmove_dx, clipmove_dy;
static long clipmove(long *x,long *y,long *z,short *sect,long dx,long dy,
                     long radius,long ceil,long floor,int mask) {
    (void)radius; (void)ceil; (void)floor; (void)mask;
    clipmove_count++; clipmove_dx=dx; clipmove_dy=dy;
    *x += 0; *y += 0; *z += 0; *sect = *sect;
    return 0;
}
static long fate_abs_long_value(long v) { return v < 0 ? -v : v; }
'''+vertical+r'''
#define CHECK(x,m) do { if(!(x)){fprintf(stderr,"FAIL: %s\n",m);return 1;} } while(0)
static void reset(void) {
 totalclock=100; sector[0].lotag=0; sector[0].floorz=100000;
 f_x=f_y=0; f_sect=0; f_vertical_timer=0; f_vertical_water_timer=0;
 f_vertical_until=0; f_defer_mode_change=0; f_force_attack_frame=0;
 f_entry_hit_x=f_entry_hit_y=0; f_vz=0; clipmove_count=0;
}
int main(void) {
 reset(); f_z=90784; fate_update_vertical_motion(0,100000,0,0,0,0);
 CHECK(f_z==90784 && f_vz==0,"standing eye holds at floor-0x2400");

 reset(); f_z=90784; fate_update_vertical_motion(0,100000,0,0,1,0);
 CHECK(f_vz==-768 && f_z==90016,"walk jump uses -0x2000 target");

 reset(); f_z=90784; fate_update_vertical_motion(0,100000,0,1,1,0);
 CHECK(f_vz==-1536 && f_z==89248,"run jump uses -0x4000 target");

 reset(); f_z=90784; fate_update_vertical_motion(0,100000,0,0,0,1);
 CHECK(f_vz==96 && f_z==90880,"crouch target moves down by 0xc00");

 reset(); f_z=95000; fate_update_vertical_motion(90000,100000,0,0,0,0);
 CHECK(f_z==95000 && f_vz==0,"target midpoint when ceiling clearance is insufficient");

 reset(); f_z=98000; sector[0].lotag=4;
 fate_update_vertical_motion(0,100000,0,0,0,0);
 CHECK(clipmove_count==1 && clipmove_dx==-0xc000L && clipmove_dy==-0xc000L,
       "water current uses original clipmove vector");
 CHECK(f_vertical_water_timer==117,"water timer cadence is 120 ticks at 40 Hz");
 CHECK(f_z<98000,"water target lowers player eye");

 reset(); f_z=98000; sector[0].lotag=4; f_vertical_water_timer=25;
 fate_update_vertical_motion(0,100000,0,0,0,0);
 CHECK(f_vertical_water_timer==22,"water timer decrements by three per movement step");

 reset(); f_z=98000; sector[0].lotag=4;
 fate_update_vertical_motion(0,100000,0xc000L,0,0,0);
 CHECK(clipmove_count==0 && f_vertical_water_timer==0,
       "water current excluded when floor hit is a sprite");

 reset(); f_z=99000; f_vz=10000; f_vertical_until=200;
 fate_update_vertical_motion(0,100000,0,0,0,0);
 CHECK(f_z==98976,"integrated Z clamps only to sector floor minus 0x400");

 reset(); f_z=93000; f_vz=-10000; f_vertical_until=200;
 fate_update_vertical_motion(90000,100000,0,0,0,0);
 CHECK(f_z==91024 && f_vz==0,"ceiling clearance clamps player eye and cancels vertical velocity");

 reset(); f_z=98000; f_vz=10000; f_vertical_until=200;
 fate_update_vertical_motion(0,100000,0,0,0,0);
 CHECK(f_z==98976 && f_vz==0,"floor clearance clamps player eye and cancels vertical velocity");

 reset(); f_z=90784; f_entry_hit_x=16000; f_entry_hit_y=-24000;
 fate_update_vertical_motion(0,100000,0,0,0,0);
 CHECK(f_defer_mode_change==1 && f_entry_hit_x==14000 && f_entry_hit_y==-21000,
       "deferred hit vectors decay by one eighth");
 CHECK(f_vertical_timer==0,"deferred hit clears vertical eye timer");

 reset(); f_z=90784; f_vz=0; f_entry_hit_x=3000; f_entry_hit_y=0;
 fate_update_vertical_motion(0,100000,0,0,0,0);
 CHECK(f_entry_hit_x==0 && f_defer_mode_change==1,
       "small residual hit vector is cleared after decay");
 fate_update_vertical_motion(0,100000,0,0,0,0);
 CHECK(f_defer_mode_change==0,"deferred mode clears after impulse settles");

 puts("vertical physics tests: standing, jump, run, crouch, ceiling midpoint, water, floor clamp and deferred impulse passed");
 return 0;
}
'''
compile_and_run("vertical_round2", vertical_harness)

# Extract the exact original table and store helpers.
table_start = SRC.index("static const FateRecordLookup f_record_lookup[129] = {")
table_brace = SRC.index("{", table_start)
depth = 0
for table_end in range(table_brace, len(SRC)):
    if SRC[table_end] == "{": depth += 1
    elif SRC[table_end] == "}":
        depth -= 1
        if depth == 0:
            table_end += 1
            break
table_block = SRC[table_start:table_end] + ";\n"
lookup_fn = extract_function(SRC, "static short fate_lookup_record_value(")
store_fn = extract_function(SRC, "static int fate_inventory_store_item(")
inventory_harness = "\n".join([
    "#include <stdio.h>",
    "typedef struct { short icon_key, sprite_type; } FateRecordLookup;",
    "static short f_inventory_grid[6][6];",
    table_block, lookup_fn, store_fn,
    "#define CHECK(x,m) do { if(!(x)){fprintf(stderr,\"FAIL: %s\\n\",m);return 1;} } while(0)",
    "int main(void) {",
    " int i, row, col;",
    " CHECK(fate_lookup_record_value(647)==643,\"record lookup 647->643\");",
    " CHECK(fate_lookup_record_value(655)==645,\"record lookup 655->645\");",
    " CHECK(fate_lookup_record_value(663)==644,\"record lookup 663->644\");",
    " CHECK(fate_lookup_record_value(440)==441,\"record lookup 440->441\");",
    " CHECK(fate_lookup_record_value(387)==387,\"record lookup 387->387\");",
    " CHECK(fate_lookup_record_value(32767)==-1,\"unknown lookup returns -1\");",
    " CHECK(fate_inventory_store_item(647)==1,\"first inventory insertion\");",
    " CHECK(f_inventory_grid[0][0]==643,\"first item stored in row-major first cell\");",
    " CHECK(fate_inventory_store_item(655)==1,\"second inventory insertion\");",
    " CHECK(f_inventory_grid[0][1]==645,\"second item stored in next cell\");",
    " for(row=0;row<6;row++) for(col=0;col<6;col++) f_inventory_grid[row][col]=(short)(row*6+col+1);",
    " CHECK(fate_inventory_store_item(663)==0,\"full 6x6 grid rejects insertion\");",
    " for(i=0;i<36;i++) CHECK(f_inventory_grid[i/6][i%6]==i+1,\"full grid remains unchanged\");",
    " puts(\"inventory record tests: recovered lookups, row-major insertion and full-grid retention passed\");",
    " return 0;", "}", ""
])
compile_and_run("inventory_round2", inventory_harness)

click_fn = extract_function(SRC, "static void fate_inventory_click(")
click_harness = r'''#include <stdio.h>
static short f_inventory_grid[6][6];
static short f_inventory_cursor_x=99, f_inventory_cursor_y=46, f_inventory_held_item;
static int sound_calls;
static void fate_sound(int a,int b,int c,int d){(void)a;(void)b;(void)c;(void)d;sound_calls++;}
''' + click_fn + r'''
#define CHECK(x,m) do { if(!(x)){fprintf(stderr,"FAIL: %s\n",m);return 1;} } while(0)
int main(void){
 f_inventory_grid[0][0]=643; fate_inventory_click();
 CHECK(f_inventory_held_item==643 && f_inventory_grid[0][0]==0,"mouse pickup removes item from cell");
 f_inventory_cursor_x=130; f_inventory_cursor_y=46; f_inventory_grid[0][1]=645; fate_inventory_click();
 CHECK(f_inventory_held_item==645 && f_inventory_grid[0][1]==643,"placing held item swaps occupied cell");
 f_inventory_cursor_x=99; fate_inventory_click();
 CHECK(f_inventory_held_item==0 && f_inventory_grid[0][0]==645,"held item drops into empty cell");
 CHECK(sound_calls==3,"each grid operation requests inventory sound 13");
 puts("inventory panel interaction tests passed"); return 0;
}
'''
compile_and_run("inventory_click_round2", click_harness)

print("Round 2 physics/item fragment tests passed.")

# The inventory background is virtual 320x200, but the rotatesprite clip is
# expressed in physical pixels. Verify it scales consistently at 320x200 and
# 640x480 while retaining the original panel/cell/cursor tiles.
draw_fn = extract_function(SRC, "static void fate_draw_inventory_panel(")
draw_harness = r'''#include <stdio.h>
#define MAXTILES 4096
static int xdim, ydim, call_count;
static short tilesizx[MAXTILES];
static short f_inventory_grid[6][6];
static short f_inventory_cursor_x=99, f_inventory_cursor_y=46;
static short f_inventory_held_item;
static long last_clip[4];
static short last_tile;
static long rotatesprite(long x,long y,long z,short a,short tile,signed char shade,
                         unsigned char pal,unsigned char flags,
                         long cx1,long cy1,long cx2,long cy2) {
    (void)x;(void)y;(void)z;(void)a;(void)shade;(void)pal;(void)flags;
    ++call_count; last_tile=tile;
    last_clip[0]=cx1;last_clip[1]=cy1;last_clip[2]=cx2;last_clip[3]=cy2;
    return 0;
}
''' + draw_fn + r'''
#define CHECK(x,m) do { if(!(x)){fprintf(stderr,"FAIL: %s\n",m);return 1;} } while(0)
int main(void) {
    tilesizx[42]=32; f_inventory_grid[0][0]=42;
    xdim=320; ydim=200; call_count=0; fate_draw_inventory_panel();
    CHECK(call_count==39,"panel draws background, 36 cells, item and cursor");
    CHECK(last_tile==0x174,"cursor uses original Fate cursor tile");
    CHECK(last_clip[0]==60 && last_clip[1]==12 && last_clip[2]==253 && last_clip[3]==199,
          "320x200 clip uses original default bounds");
    xdim=640; ydim=480; call_count=0; fate_draw_inventory_panel();
    CHECK(call_count==39,"high-resolution panel draw count");
    CHECK(last_clip[0]==120 && last_clip[1]==28 && last_clip[2]==506 && last_clip[3]==477,
          "640x480 clip scales the original virtual bounds");
    puts("inventory rendering tests: original tiles and 320x200 / 640x480 clipping passed");
    return 0;
}
'''
compile_and_run("inventory_render_round2", draw_harness)
print("Round 2 rendering extension passed.")
