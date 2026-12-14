from pathlib import Path
import subprocess, tempfile
repo=Path(__file__).resolve().parents[2]
src=(repo/'Game/src/fate.c').read_text()
# Extract exact terminal table/declaration block
start=src.index('typedef struct FateTeleportTerminal')
end=src.index('static int fate_stricmp', start)
table=src[start:end]
# Also extract the map-path resolver used by the terminal loader.
rstart=src.index('static int fate_try_map_path')
rbrace=src.index('{', rstart)
rdepth=0
rend=None
for i in range(rbrace,len(src)):
    if src[i]=='{': rdepth+=1
    elif src[i]=='}':
        rdepth-=1
        if rdepth==0:
            # include the immediately following resolver definition too
            next_start=src.index('static int fate_resolve_map_file', i)
            next_brace=src.index('{', next_start)
            depth2=0
            for j in range(next_brace,len(src)):
                if src[j]=='{': depth2+=1
                elif src[j]=='}':
                    depth2-=1
                    if depth2==0:
                        resolver=src[rstart:j+1]
                        break
            break
# Extract helper function using brace matching
start=src.index('static int fate_check_teleport_terminals(void)')
brace=src.index('{',start)
depth=0
end=None
for i in range(brace,len(src)):
    if src[i]=='{': depth+=1
    elif src[i]=='}':
        depth-=1
        if depth==0:
            end=i+1; break
func=src[start:end]
harness=r'''#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#define MAXSPRITES 4096
#define MAXSTATUS 1024
#define FATE_MAXDOORS 31
#define FATE_MAXANIM 512
#define FATE_MAXACTIVESEQ 512
#define FATE_MAXEVENTS 101
struct Spr { int statnum, lotag, hitag, extra; } sprite[MAXSPRITES];
struct Sect { long floorz; } sector[16];
int numsectors=1;
long totalclock=1000;
static const char fate_levels[27][20] = {"nukeland","v15","security","alter","power","power2","basment","start","tst08","tst09","tst10","tst11","tst12","tst13","tst14","tst15","tst16","tst17","tst18","tst19","tst20","tst21","tst22","tst23","tst24","doors","TERM"};
static int f_level=7, f_level_changed=0, f_terminal_special_message_shown=0;
static short f_previous_sector=-1;
char game_dir[512] = "";
static unsigned char f_level_icons[26][3];
static int f_movecount=0, f_seqcount=0, f_projectile_count=0, f_eventcount=0;
static short f_projectile_list[513];
static long f_x=0,f_y=0,f_z=0,f_vz=0;
static short f_ang=0,f_sect=0;
static short f_icon_left=1,f_icon_mid=0,f_icon_right=1;
static char f_msg[82]; static long f_msg_until=0;
static long f_kb_fwd=10,f_kb_str=20,f_kb_turn=30;
static signed char f_in_fwd=1,f_in_str=2,f_in_turn=3;
static long f_turn_ring[17]; static int f_turn_idx=2;
static long f_mouse_dx=12; static int f_use_held=1;
static int f_wpn_state=4,f_wpn_pending_action=1,f_wpn_tick=0,f_wpn_displayed_weapon=1,f_selected_weapon=1,f_wpn_tile=100;
static int f_primary_latched=0,f_secondary_latched=0,f_wpn_requested_weapon=1;
static long f_wpn_bob_angle=0x400,f_wpn_bob_scale=1,f_wpn_bob_limit=64;
static unsigned char f_wpn_idle=1;
static short f_vertical_timer=0;
static long f_vertical_until=0,f_entry_hit_x=0,f_entry_hit_y=0;
static short f_defer_mode_change=0,f_force_attack_frame=0;
static int f_hook_guard=1,f_hook_done=1; static short f_hook_prev=1;
struct Wpn { short base_tile,ready_tile; };
static const struct Wpn fate_weapon_animations[4]={{0,0},{1033,1035},{1021,1024},{1067,1069}};
static void fate_remove_sprite(short p) { sprite[p].statnum=MAXSTATUS; }
static long fate_abs_long_value(long x){return x<0?-x:x;}
static void fate_init_board_sprites(void){}
static void fate_register_doors(void){}
static void fate_actor_load_board(int level){(void)level;}
static void fate_init_crushers(void){}
static int load_result=0, map_open_result=1;
static long kopen4load(const char *n,int grp){(void)n;(void)grp;return map_open_result;}
static void kclose(long h){(void)h;}
static int loadboard(const char *n,long *x,long *y,long *z,short *a,short *s){
  (void)n; if(load_result<0)return -1; *x=123;*y=456;*z=7000;*a=777;*s=0; return 0;
}
static void updatesector(long x,long y,short *s){(void)x;(void)y;*s=0;}
'''
harness += table + '\n' + resolver + '\n' + func + r'''
#define CHECK(x,msg) do { if(!(x)){fprintf(stderr,"FAIL: %s\n",msg);return 1;} } while(0)
int main(void){
    /* START -> BASMENT, exact coordinates, angle and per-level key persistence. */
    f_level=7; f_x=12544; f_y=36736; f_movecount=0; f_seqcount=0; f_projectile_count=0;
    CHECK(fate_check_teleport_terminals()==1,"start-to-basment transition");
    CHECK(f_level==6 && f_level_changed==1,"destination board index");
    CHECK(f_x==-2176 && f_y==896 && f_ang==1018,"destination coordinates and angle");
    CHECK(f_icon_left==0 && f_icon_mid==0 && f_icon_right==0,"destination board keys restored");
    CHECK(f_level_icons[7][0]==1 && f_level_icons[7][2]==1,"source board keys saved");
    CHECK(f_movecount==0 && f_seqcount==0 && f_projectile_count==0,"board runtime lists reset");
    CHECK(f_kb_fwd==0 && f_mouse_dx==0 && f_wpn_state==0,"stale controls reset");

    /* BASMENT -> START, the reverse link must restore the START key state. */
    f_level_changed=0; f_level=6; f_x=-2176; f_y=2432; f_movecount=0; f_seqcount=0;
    CHECK(fate_check_teleport_terminals()==1,"basment-to-start transition");
    CHECK(f_level==7 && f_x==12576 && f_y==38272 && f_ang==1052,"reverse destination");
    CHECK(f_icon_left==1 && f_icon_right==1,"returning board keys restored");

    /* START's second pad leads to POWER. */
    f_level_changed=0; f_level=7; f_x=6080; f_y=26176; f_movecount=0; f_seqcount=0;
    CHECK(fate_check_teleport_terminals()==1,"start-to-power transition");
    CHECK(f_level==4 && f_x==-14039 && f_y==13239 && f_ang==880,"power destination");

    /* POWER <-> POWER2 are the other two supplied-board links. */
    f_level_changed=0; f_level=4; f_x=-3328; f_y=14336;
    CHECK(fate_check_teleport_terminals()==1,"power-to-power2 transition");
    CHECK(f_level==5 && f_x==-39680 && f_y==6144 && f_ang==512,"power2 destination");
    f_level_changed=0; f_level=5; f_x=-40448; f_y=6144;
    CHECK(fate_check_teleport_terminals()==1,"power2-to-power transition");
    CHECK(f_level==4 && f_x==-960 && f_y==14336 && f_ang==512,"reverse power destination");

    /* A moving prop or active sequence blocks a terminal, after projectiles
       are removed just as in Fate-RE. */
    f_level_changed=0; f_level=7; f_x=12544; f_y=36736; f_movecount=1;
    f_projectile_count=1; f_projectile_list[0]=42; sprite[42].statnum=0;
    CHECK(fate_check_teleport_terminals()==0 && f_level==7,"moving-sprite gate");
    CHECK(f_projectile_count==0 && sprite[42].statnum==MAXSTATUS,"projectiles removed before gate");
    f_movecount=0; f_seqcount=1;
    CHECK(fate_check_teleport_terminals()==0 && f_level==7,"active-sequence gate");

    /* A missing board is rejected by the resource-layer preflight before
       old-board sprite tags are cleared. */
    f_seqcount=0; f_level=7; f_x=12544; f_y=36736; map_open_result=-1;
    CHECK(fate_check_teleport_terminals()==0 && f_level==7,"missing board keeps current level");
    CHECK(strstr(f_msg,"NOT INCLUDED")!=NULL,"missing board message");

    puts("teleport harness: routes, persistence, collision gates and map preflight passed"); return 0;
}
'''
tmp=Path(tempfile.mkdtemp(prefix='fate-teleport-test-'))
cfile=tmp/'teleport_harness.c'
exe=tmp/'teleport_harness'
cfile.write_text(harness)
subprocess.run(['gcc','-std=gnu89','-Wall','-Wextra','-Werror','-o',str(exe),str(cfile)],check=True)
subprocess.run([str(exe)],check=True)
