from pathlib import Path
import re
import subprocess
import tempfile

repo = Path(__file__).resolve().parents[2]
neu = (repo / 'Game/src/fate.c').read_text()
actor = (repo / 'Game/src/fate_actor.inc').read_text()
fatere_root = Path('/mnt/data/work_fatere5/Fate-RE-main')


def extract_function(src: str, signature: str) -> str:
    start = src.index(signature)
    brace = src.index('{', start)
    depth = 0
    for pos in range(brace, len(src)):
        if src[pos] == '{':
            depth += 1
        elif src[pos] == '}':
            depth -= 1
            if depth == 0:
                return src[start:pos + 1]
    raise RuntimeError(f'unclosed function: {signature}')


def compile_run(name: str, code: str) -> None:
    with tempfile.TemporaryDirectory(prefix=f'fate-{name}-') as tmp:
        cfile = Path(tmp) / f'{name}.c'
        exe = Path(tmp) / name
        cfile.write_text(code)
        subprocess.run(
            ['gcc', '-std=gnu89', '-Wall', '-Wextra', '-Werror', '-o', str(exe), str(cfile)],
            check=True,
        )
        subprocess.run([str(exe)], check=True)


# 1) The directional tile list must remain identical to Fate-RE's source list.
re_view = (fatere_root / 'src/fate/sprite_view.c').read_text()

def directional_tiles(src: str, marker: str, end_marker: str) -> set[int]:
    start = src.index(marker)
    end = src.index(end_marker, start)
    return {int(v) for v in re.findall(r'case\s+(\d+)', src[start:end])}

neu_tiles = directional_tiles(neu, 'static int fate_is_directional_actor_tile', 'static void fate_update_sprite_view')
re_tiles = directional_tiles(re_view, 'switch (s->tile)', 'mode = frame_status_mask')
assert neu_tiles == re_tiles, f'directional tile mismatch: NeuFate-only={neu_tiles-re_tiles}, Fate-RE-only={re_tiles-neu_tiles}'

helper = extract_function(neu, 'static int fate_is_directional_actor_tile(short tile)')
view_fn = extract_function(neu, 'static void fate_update_sprite_view(void)')
compile_run('directional_view', r'''
#include <stdio.h>
#define MAXSPRITESONSCREEN 1024
#define MAXTILES 4096
typedef struct { long x,y; short ang,picnum,cstat; } spritetype;
static spritetype tsprite[MAXSPRITESONSCREEN];
static unsigned long picanm[MAXTILES];
static long spritesortcnt=1, f_x=0, f_y=0;
static short f_directional_view_count, f_directional_view_base, f_directional_view_selected;
static int angle_result;
static int getangle(long x,long y) { (void)x; (void)y; return angle_result; }
''' + helper + '\n' + view_fn + r'''
#define CHECK(x,m) do { if(!(x)){fprintf(stderr,"FAIL %s\n",m);return 1;} } while(0)
int main(void) {
    static const int angles[8]={1152,896,640,384,128,1920,1664,1408};
    static const int tiles[8]={2672,2673,2674,2675,2676,2675,2674,2673};
    int i;
    picanm[2672]=0;
    for(i=0;i<8;i++) {
        tsprite[0].x=100; tsprite[0].y=0; tsprite[0].ang=0;
        tsprite[0].picnum=2672; tsprite[0].cstat=0;
        angle_result=angles[i];
        fate_update_sprite_view();
        CHECK(tsprite[0].picnum==tiles[i],"direction frame selection");
        CHECK(f_directional_view_count==1,"directional sprite count");
        CHECK(f_directional_view_base==2672,"directional base diagnostic");
        CHECK(f_directional_view_selected==tiles[i],"directional selected diagnostic");
        CHECK(((tsprite[0].cstat & 4)!=0)==(i>=5),"mirrored view bit");
    }
    puts("directional-view harness: all eight views and mirror flags passed");
    return 0;
}
''')

# 2) Player death sentinel and armor/difficulty arithmetic.
status_fn = extract_function(neu, 'static void fate_adjust_status_value(short delta)')
compile_run('player_death', r'''
#include <stdio.h>
static long f_health_tenths;
static short f_armor_tenths;
static int f_player_dead;
static short f_difficulty_divisor;
''' + status_fn + r'''
#define CHECK(x,m) do { if(!(x)){fprintf(stderr,"FAIL %s\n",m);return 1;} } while(0)
int main(void) {
    f_health_tenths=100; f_armor_tenths=0; f_player_dead=0; f_difficulty_divisor=2;
    fate_adjust_status_value(-400);
    CHECK(f_player_dead==1 && f_health_tenths==-1,"health depletion enters dead state");
    fate_adjust_status_value(1000);
    CHECK(f_player_dead==1 && f_health_tenths==-1,"dead player cannot be revived by later status changes");
    f_health_tenths=1000; f_armor_tenths=100; f_player_dead=0; f_difficulty_divisor=2;
    fate_adjust_status_value(-200);
    CHECK(f_health_tenths==950 && f_armor_tenths==50,"armor and health share half damage");
    puts("player-death harness: depletion sentinel, no-revive and armor split passed");
    return 0;
}
''')

# 3) Corpses widen once, matching projectile_hit.c, and ignore subsequent hits.
hit_fn = extract_function(actor, 'static int fate_apply_projectile_hit(short target, short projectile)')
compile_run('corpse_repeat', r'''
#include <stdio.h>
#define MAXSPRITES 64
#define FATE_ACTOR_SLOTS 8
typedef struct { short health; short kind; } FateActor;
typedef struct { long z; short cstat,picnum,sectnum,owner,lotag; unsigned char xrepeat; } spritetype;
typedef struct { long floorz; } sectortype;
static FateActor f_act[FATE_ACTOR_SLOTS];
static short f_sprmap[MAXSPRITES];
static spritetype sprite[MAXSPRITES];
static sectortype sector[8];
static int sequence_count;
static void fate_start_sequence(short s) { (void)s; ++sequence_count; }
''' + hit_fn + r'''
#define CHECK(x,m) do { if(!(x)){fprintf(stderr,"FAIL %s\n",m);return 1;} } while(0)
int main(void) {
    int i; for(i=0;i<MAXSPRITES;i++) f_sprmap[i]=-1;
    f_sprmap[5]=0; f_act[0].health=100; f_act[0].kind=0;
    sprite[5].sectnum=1; sprite[5].xrepeat=33; sector[1].floorz=9000;
    sprite[6].lotag=0x100; sprite[6].owner=1;
    CHECK(fate_apply_projectile_hit(5,6)==1,"actor collision classified");
    CHECK(f_act[0].kind==3 && sprite[5].xrepeat==66 && sprite[5].cstat==0,"death widens once");
    CHECK(sequence_count==1,"death sequence starts once");
    CHECK(fate_apply_projectile_hit(5,6)==1,"dead actor collision ignored");
    CHECK(sprite[5].xrepeat==66 && sequence_count==1,"corpse not widened or sequenced twice");
    CHECK(fate_apply_projectile_hit(7,6)==0,"non-actor remains generic collision");
    puts("corpse harness: original one-time horizontal widening preserved");
    return 0;
}
''')

# 4) Sector dispatch compares the full hitag; sprite dispatch compares low byte.
dispatch_fn = extract_function(neu, 'static void fate_dispatch_hit(int hit)')
compile_run('crusher_dispatch', r'''#include <stdio.h>
#define MAXSPRITES 8
#define MAXSTATUS 100
#define MAXSECTORS 8
typedef struct { short lotag,hitag,statnum; } Entity;
static Entity sector[MAXSECTORS], sprite[MAXSPRITES];
static int numsectors=MAXSECTORS;
static int crusher_calls, activation_calls, sequence_calls;
static void fate_crusher_toggle_sector(short s){(void)s;++crusher_calls;}
static void fate_activate_sector(short s){(void)s;++activation_calls;}
static void fate_start_sequence(short s){(void)s;++sequence_calls;}
''' + dispatch_fn + '\n' + r'''#define CHECK(x,m) do { if(!(x)){fprintf(stderr,"FAIL %s\n",m);return 1;} } while(0)
int main(void) {
    sector[1].lotag=106; sector[1].hitag=0x0151;
    sector[2].lotag=106; sector[2].hitag=0x0252;
    sector[3].lotag=1; sector[3].hitag=0x0151;
    sprite[4].statnum=1; sprite[4].lotag=0x0100; sprite[4].hitag=0x0352;
    fate_dispatch_hit(0x0151);
    CHECK(crusher_calls==1,"full 16-bit hitag selects only matching crusher sector");
    CHECK(activation_calls==1,"ordinary sector with exact hitag activates");
    CHECK(sequence_calls==0,"sprite with different low byte does not fire");
    fate_dispatch_hit(0x0252);
    CHECK(crusher_calls==2,"second full-tag crusher match activates");
    CHECK(sequence_calls==1,"sprite dispatch compares the low byte");
    puts("crusher-dispatch harness: full sector tags and low-byte sprite tags passed");
    return 0;
}
''')

# 4b) Direct Use follows player_activation_motion.c: nonzero hitag sectors
# are activated through switch dispatch, not as direct-use sectors.
use_fn = extract_function(neu, 'static void fate_use(void)')
compile_run('direct_use', r'''#include <stdio.h>
#define MAXSPRITES 8
#define MAXSTATUS 100
typedef struct { short lotag,hitag,picnum,overpicnum,statnum; } Entity;
static Entity sector[8], wall[8], sprite[MAXSPRITES];
static int numsectors=8;
static long f_x=0,f_y=0,f_z=0;
static short f_sect=0,f_ang=0;
static int near_sector=3, near_wall=-1, near_sprite=-1;
static int activation_calls, dispatch_calls;
static void neartag(long x,long y,long z,short sec,short ang,short *ns,short *nw,short *nsp,long *nd,long range,short mask)
{(void)x;(void)y;(void)z;(void)sec;(void)ang;(void)range;(void)mask;*ns=near_sector;*nw=near_wall;*nsp=near_sprite;*nd=0;}
static void fate_activate_sector(short s){(void)s;++activation_calls;}
static void fate_dispatch_hit(int h){(void)h;++dispatch_calls;}
''' + use_fn + r'''int main(void) {
    sector[3].lotag=106; sector[3].hitag=151;
    fate_use();
    if(activation_calls!=0 || dispatch_calls!=0) return 1;
    near_sector=4; sector[4].lotag=1; sector[4].hitag=0;
    fate_use();
    if(activation_calls!=1) return 2;
    puts("direct-use harness: tagged crusher is not directly activated; ordinary use sector works");
    return 0;
}
''')

# 5) Difficulty menu has Fate's four choices and the original divisors, and
# normal startup or explicit -menu routes through it.
diff_fn = extract_function(neu, 'static int fate_difficulty_menu(void)')
assert '"EASY", "MEDIUM", "HARD", "PREVIOUS MENU"' in diff_fn
assert 'f_difficulty_divisor = 4' in diff_fn and 'f_difficulty_divisor = 2' in diff_fn and 'f_difficulty_divisor = 1' in diff_fn
assert 'if (argc <= 1 || force_menu)' in neu
assert 'if (fate_difficulty_menu()) break;' in neu

# 6) Direct crusher use and actor corpses are bounded; crusher bank remains exact 64 bytes.
crusher_start = neu.index('#pragma pack(push, 1)\ntypedef struct FateCrusher')
crusher_end = neu.index('static FateCrusher f_crushers[16];', crusher_start)
crusher_type = neu[crusher_start:crusher_end]
# Win32 long is 32-bit; use int in the host-GCC layout harness.
crusher_type = re.sub(r'\blong\b', 'int', crusher_type)
compile_run('crusher_layout', r'''
#include <stdio.h>
''' + crusher_type + r'''
int main(void) { if(sizeof(FateCrusher)!=64) return 1; puts("crusher layout: packed DOS 64-byte entry preserved"); return 0; }
''')

print('Fate issue regression suite passed.')
