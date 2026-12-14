#!/usr/bin/env python3
"""Compile the actual pickup/lookup helpers from NeuFate's fate.c."""
from pathlib import Path
import subprocess, tempfile

ROOT = Path(__file__).resolve().parents[2]
SRC = (ROOT / 'Game/src/fate.c').read_text(encoding='utf-8')

def extract_function(source, signature):
    start = source.index(signature)
    brace = source.index('{', start)
    depth = 0
    in_string = in_char = escaped = line = block = False
    i = brace
    while i < len(source):
        c = source[i]
        n = source[i+1] if i+1 < len(source) else ''
        if line:
            if c == '\n': line = False
        elif block:
            if c == '*' and n == '/': block = False; i += 1
        elif in_string:
            if escaped: escaped = False
            elif c == '\\': escaped = True
            elif c == '"': in_string = False
        elif in_char:
            if escaped: escaped = False
            elif c == '\\': escaped = True
            elif c == "'": in_char = False
        else:
            if c == '/' and n == '/': line = True; i += 1
            elif c == '/' and n == '*': block = True; i += 1
            elif c == '"': in_string = True
            elif c == "'": in_char = True
            elif c == '{': depth += 1
            elif c == '}':
                depth -= 1
                if depth == 0: return source[start:i+1]
        i += 1
    raise RuntimeError(signature)

# Extract the 129-entry table exactly as embedded in fate.c.
table_start = SRC.index('static const FateRecordLookup f_record_lookup[129] = {')
table_brace = SRC.index('{', table_start)
depth = 0
for table_end in range(table_brace, len(SRC)):
    if SRC[table_end] == '{': depth += 1
    elif SRC[table_end] == '}':
        depth -= 1
        if depth == 0:
            table_end += 1
            break
table = SRC[table_start:table_end] + ';\n'
funcs = '\n'.join(extract_function(SRC, sig) for sig in (
    'static short fate_lookup_record_value(',
    'static int fate_inventory_store_item(',
    'static void fate_heal_player(',
    'static void fate_collect_pickups_in_sector('
))

code = r'''#include <stdio.h>
#include <string.h>
#define MAXTILES 4096
#define MAXSTATUS 1024
#define MAXSPRITES 64
typedef struct {
 long x,y,z; short cstat,picnum; signed char shade;
 unsigned char pal,clipdist,filler,xrepeat,yrepeat;
 signed char xoffset,yoffset;
 short sectnum,statnum,ang,owner,xvel,yvel,zvel,lotag,hitag,extra;
} spritetype;
static spritetype sprite[MAXSPRITES];
static short headspritesect[8], nextspritesect[MAXSPRITES], tilesizy[MAXTILES];
static short numsectors=1;
static long f_x=0,f_y=0,f_z=0;
static long f_health_tenths=1000,f_armor_tenths=0;
static short f_effect_count=0,f_selected_inventory_slot=0;
static short f_weapon_stock[8]={1,1,0,0,0,0,0,0};
static short f_item_enabled[8]={1,0,0,0,0,0,0,0};
static short f_inventory_grid[6][6];
static short f_interaction_state[16],f_status_flag;
static short f_icon_left,f_icon_mid,f_icon_right;
static int last_text=-1,last_sound=-1;
static long fate_wrap_sub(long a,long b){return (long)((unsigned long)a-(unsigned long)b);}
static long fate_abs_long_value(long x){return x<0?(long)(0UL-(unsigned long)x):x;}
static void fate_select_item(int item){last_text=item;}
static void fate_sound(long id,long x,long y,long flags){(void)x;(void)y;(void)flags;last_sound=(int)id;}
static void fate_remove_sprite(short i){sprite[i].statnum=MAXSTATUS;}
typedef struct { short icon_key, sprite_type; } FateRecordLookup;
'''+table+'\n'+funcs+r'''
#define CHECK(x,m) do { if(!(x)){fprintf(stderr,"FAIL: %s\n",m);return 1;} } while(0)
static void reset_one(short tile, short hitag) {
 memset(sprite,0,sizeof(sprite)); memset(nextspritesect,0xff,sizeof(nextspritesect));
 memset(f_interaction_state,0,sizeof(f_interaction_state));
 headspritesect[0]=1; nextspritesect[1]=-1;
 sprite[1].picnum=tile; sprite[1].sectnum=0; sprite[1].z=0;
 sprite[1].hitag=hitag; sprite[1].statnum=1;
 last_sound=last_text=-1;
}
int main(void) {
 int i,row,col; for(i=0;i<MAXTILES;i++) tilesizy[i]=64;
 CHECK(f_item_enabled[0]==1 && f_item_enabled[1]==0,"initial weapon enable state");
 reset_one(507,3); fate_collect_pickups_in_sector(0);
 CHECK(f_icon_left==1 && sprite[1].statnum==MAXSTATUS && f_interaction_state[3]==1,"left key pickup and tag activation");
 CHECK(last_sound==6 && last_text==12,"key pickup sound and message");
 reset_one(564,0); fate_collect_pickups_in_sector(0);
 CHECK(f_item_enabled[1]==1 && f_weapon_stock[1]==6 && f_selected_inventory_slot==1,"weapon pickup unlocks slot and adds stock");
 CHECK(sprite[1].statnum==MAXSTATUS && last_text==8,"weapon pickup consumed with message");
 reset_one(603,0); f_health_tenths=500; fate_collect_pickups_in_sector(0);
 CHECK(f_health_tenths==750 && sprite[1].statnum==MAXSTATUS && last_sound==9,"health pickup adds 250 tenths");
 reset_one(603,0); f_health_tenths=999; fate_collect_pickups_in_sector(0);
 CHECK(f_health_tenths==999 && sprite[1].statnum==MAXSTATUS,"recovery caps at 999 tenths");
 reset_one(603,0); f_health_tenths=1000; fate_collect_pickups_in_sector(0);
 CHECK(f_health_tenths==1000 && sprite[1].statnum==1,"full health leaves pickup in world");
 reset_one(647,0); fate_collect_pickups_in_sector(0);
 CHECK(f_inventory_grid[0][0]==643 && sprite[1].statnum==MAXSTATUS,"record-backed item stored by recovered type");
 for(row=0;row<6;row++) for(col=0;col<6;col++) f_inventory_grid[row][col]=(short)(row*6+col+1);
 reset_one(647,0); fate_collect_pickups_in_sector(0);
 CHECK(sprite[1].statnum==1,"full inventory leaves original world sprite");
 reset_one(1209,0); f_item_enabled[1]=1; f_weapon_stock[1]=0; f_selected_inventory_slot=0; fate_collect_pickups_in_sector(0);
 CHECK(f_weapon_stock[1]==30 && f_selected_inventory_slot==1 && sprite[1].statnum==MAXSTATUS,"ammo pickup restocks and selects enabled empty slot");
 reset_one(577,0); f_effect_count=0; fate_collect_pickups_in_sector(0);
 CHECK(f_effect_count==20 && sprite[1].statnum==MAXSTATUS,"effect pickup increments counter");
 puts("pickup tests: exact keys, weapons, ammo, health cap, record inventory and full-grid retention passed");
 return 0;
}
'''
with tempfile.TemporaryDirectory(prefix='neufate-pickups-round2-') as td:
    c=Path(td)/'test.c'; exe=Path(td)/'test'
    c.write_text(code, encoding='utf-8')
    subprocess.run(['gcc','-std=gnu89','-Wall','-Wextra','-Werror','-o',str(exe),str(c)],check=True)
    subprocess.run([str(exe)],check=True)
