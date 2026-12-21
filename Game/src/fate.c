/* fate.c -- Fate (October 18 1996 DOS demo) game layer for the 13Duke port.
 *
 * Ported from the Fate-RE reconstruction. Every routine below names the
 * Fate-RE source it came from and the original FATE.EXE address where known.
 * Items marked [ASSUMED] remain behavioral approximations; items marked
 * [STUB] are known-missing. See FATE-PORT.md for the current source audit.
 *
 * The Build engine itself is *not* ported here: 13Duke already carries a C
 * Build engine, and Fate-RE's engine sources are a disassembly of the same
 * October 1995 snapshot.  This file is only the game layer on top of it.
 */
#include "duke3d.h"
#include "fate.h"
#include "SDL.h"
#include "SDL_mixer.h"
#include <string.h>
#include <stdio.h>

extern int32 ScreenMode, ScreenWidth, ScreenHeight;   /* config.c */
extern char paletteloaded; /* engine.c: set by loadpalette() */

/* ------------------------------------------------------------------------ */
/*  Level table  (level_name_defaults.asm, DS:0x2041, 20-byte slots)         */
/* ------------------------------------------------------------------------ */
static const char fate_levels[FATE_NUMLEVELS][20] =
{
    "nukeland", "v15", "security", "alter", "power", "power2", "basment",
    "start",
    "tst08", "tst09", "tst10", "tst11", "tst12", "tst13", "tst14", "tst15",
    "tst16", "tst17", "tst18", "tst19", "tst20", "tst21", "tst22", "tst23",
    "tst24",
    "doors", "TERM"
};

static int  f_level = 7;               /* DS:0x7f87e, selected level index   */
/* Fate-RE marks a board modified when it is left and subsequently loads its
 * saved .MOD map on return.  These flags live for the current game session. */
static unsigned char f_level_modified[26];

/* teleport_terminals[26][6] from Fate-RE's terminal_and_inventory_defaults.c.
 * Each board has at most five terminals; x == -1 is the list sentinel.  These
 * are world coordinates and destination angles, not approximate triggers. */
typedef struct FateTeleportTerminal
{
    long x, y, destination_x, destination_y;
    unsigned char level;
    short entry;
} FateTeleportTerminal;
#define FATE_TERMINAL(x,y,dx,dy,level,angle) {x,y,dx,dy,level,angle}
#define FATE_TERMINAL_END {-1,0,0,0,0,0}
#define FATE_TERMINAL_EMPTY { FATE_TERMINAL_END }
static const FateTeleportTerminal fate_teleport_terminals[26][6] =
{
    { FATE_TERMINAL(24704,20992,-25587,-1966,1,1583), FATE_TERMINAL_END },
    { FATE_TERMINAL(-12158,2916,-3011,23545,2,4), FATE_TERMINAL_END },
    { FATE_TERMINAL(109,26796,38589,19390,0,177), FATE_TERMINAL_END },
    FATE_TERMINAL_EMPTY,
    { FATE_TERMINAL(-3328,14336,-39680,6144,5,512), FATE_TERMINAL_END },
    { FATE_TERMINAL(-40448,6144,-960,14336,4,512),
      FATE_TERMINAL(30459,-22010,30459,-22010,5,100), FATE_TERMINAL_END },
    { FATE_TERMINAL(-2176,2432,12576,38272,7,1052), FATE_TERMINAL_END },
    { FATE_TERMINAL(12544,36736,-2176,896,6,1018),
      FATE_TERMINAL(6080,26176,-14039,13239,4,880), FATE_TERMINAL_END },
    FATE_TERMINAL_EMPTY, FATE_TERMINAL_EMPTY, FATE_TERMINAL_EMPTY,
    FATE_TERMINAL_EMPTY, FATE_TERMINAL_EMPTY, FATE_TERMINAL_EMPTY,
    FATE_TERMINAL_EMPTY, FATE_TERMINAL_EMPTY, FATE_TERMINAL_EMPTY,
    FATE_TERMINAL_EMPTY, FATE_TERMINAL_EMPTY, FATE_TERMINAL_EMPTY,
    FATE_TERMINAL_EMPTY, FATE_TERMINAL_EMPTY, FATE_TERMINAL_EMPTY,
    FATE_TERMINAL_EMPTY, FATE_TERMINAL_EMPTY,
    { FATE_TERMINAL(28710,29546,-6408,17659,4,9), FATE_TERMINAL_END }
};
#undef FATE_TERMINAL
#undef FATE_TERMINAL_END
#undef FATE_TERMINAL_EMPTY

/* Fate keeps collected key icons separately for each visited level. */
static unsigned char f_level_icons[26][3];
static int f_level_changed;
static int f_terminal_special_message_shown;
/* F1 diagnostics: 0=not at a terminal, 1=waiting for moving/sequence lists,
 * 2=destination unavailable, 3=board load failed, 4=transition succeeded,
 * 5=same-level special terminal (not reconstructed yet). */
static short f_terminal_diag_state;
static short f_terminal_diag_slot = -1;
static short f_terminal_diag_level = -1;
static short f_terminal_diag_from = -1;
static long f_terminal_diag_x, f_terminal_diag_y;
static long f_terminal_diag_dest_x, f_terminal_diag_dest_y;

static int fate_stricmp(const char *a, const char *b)
{
    for (;; a++, b++)
    {
        int ca = (unsigned char)*a, cb = (unsigned char)*b;
        if (ca >= 'A' && ca <= 'Z') ca += 32;
        if (cb >= 'A' && cb <= 'Z') cb += 32;
        if (ca != cb) return ca - cb;
        if (!ca) return 0;
    }
}

/* select_map.c / main_load_selection() at 0x3b404..0x3b496 */
int fate_select_map(const char *name, char *filename)
{
    int i;
    for (i = 0; i <= 25; i++)
    {
        if (!fate_stricmp(name, fate_levels[i]))
        {
            f_level = i;
            strcpy(filename, name);        /* original keeps the typed case */
            strcat(filename, ".map");      /* board_loader_messages: ".map" */
            return i;
        }
        if (!fate_stricmp(fate_levels[i], "TERM")) return -1;
    }
    return -1;
}

/* Resolve loose map files from either the launch directory or the selected
 * game directory. loadboard() itself calls kopen4load(), not TCkopen4load(),
 * so the resolved path must include game_dir explicitly when it is set. */
extern char game_dir[512];
static int fate_try_map_path(const char *candidate, char *resolved, size_t capacity)
{
    long handle;
    size_t n;
    if (!candidate || !candidate[0]) return 0;
    n = strlen(candidate);
    if (n + 1 > capacity) return 0;
    handle = kopen4load(candidate, 0);
    if (handle < 0) return 0;
    kclose(handle);
    memcpy(resolved, candidate, n + 1);
    return 1;
}

static int fate_resolve_map_file(const char *filename, char *resolved, size_t capacity)
{
    char candidate[640];
    size_t n, g;
    if (!filename || !filename[0] || !resolved || capacity == 0) return 0;
    n = strlen(filename);
    if (n + 1 > capacity || n + 5 >= sizeof(candidate)) return 0;

    if (fate_try_map_path(filename, resolved, capacity)) return 1;

    strcpy(candidate, "bin/");
    strcat(candidate, filename);
    if (fate_try_map_path(candidate, resolved, capacity)) return 1;

    g = strlen(game_dir);
    if (g > 0 && g + n + 2 < sizeof(candidate))
    {
        strcpy(candidate, game_dir);
        if (candidate[g - 1] != '/' && candidate[g - 1] != '\\') strcat(candidate, "\\");
        strcat(candidate, filename);
        if (fate_try_map_path(candidate, resolved, capacity)) return 1;

        if (g + n + 6 < sizeof(candidate))
        {
            strcpy(candidate, game_dir);
            if (candidate[g - 1] != '/' && candidate[g - 1] != '\\') strcat(candidate, "\\");
            strcat(candidate, "bin\\");
            strcat(candidate, filename);
            if (fate_try_map_path(candidate, resolved, capacity)) return 1;
        }
    }
    return 0;
}

/* Construct the per-level filename used by Fate's gameplay_update path.
 * An unmodified board is loaded from its original .MAP.  Once it has been
 * left, the board is saved beside that source as .MOD and every later visit
 * must load that file instead.  If the original is only in a GRP, the
 * resolved input name still gives us a writable loose-file name. */
static int fate_level_map_filename(int level, int modified, int require_exists,
                                   char *out, size_t capacity)
{
    char base[96], base_path[128], candidate[128], found[128];
    char *dot, *slash1, *slash2, *slash;
    size_t n;
    if (level < 0 || level >= 26 || !out || capacity == 0) return 0;
    sprintf(base, "%s.map", fate_levels[level]);
    if (fate_resolve_map_file(base, base_path, sizeof(base_path)))
    {
        strcpy(candidate, base_path);
        if (modified)
        {
            dot = strrchr(candidate, '.');
            slash1 = strrchr(candidate, '/');
            slash2 = strrchr(candidate, '\\');
            slash = slash1;
            if (slash2 && (!slash || slash2 > slash)) slash = slash2;
            if (!dot || (slash && dot < slash)) dot = candidate + strlen(candidate);
            n = (size_t)(dot - candidate);
            if (n + 5 >= sizeof(candidate)) return 0;
            candidate[n] = 0;
            strcat(candidate, ".MOD");
        }
    }
    else
    {
        if (!modified) return 0;
        sprintf(candidate, "%s.MOD", fate_levels[level]);
    }
    if (strlen(candidate) + 1 > capacity) return 0;
    if (require_exists)
    {
        if (!fate_resolve_map_file(candidate, found, sizeof(found))) return 0;
        if (strlen(found) + 1 > capacity) return 0;
        strcpy(out, found);
    }
    else
        strcpy(out, candidate);
    return 1;
}

/* ------------------------------------------------------------------------ */
/*  C runtime rand()  (Watcom 10.5 CLIB3R rand.obj; verified against the     */
/*  "rand" values recorded in Fate-RE tools/data/start-door-hitscan.json:    */
/*  seed 1 -> 16838, seed 4 -> 1817)                                         */
/* ------------------------------------------------------------------------ */
static unsigned int f_seed = 1;
static int fate_rand(void)
{
    f_seed = f_seed * 1103515245u + 12345u;
    return (int)((f_seed >> 16) & 0x7fff);
}


/* Exact DATA table at FATE.EXE linear address 0x82c07, 129 records with a
 * 31-byte stride. Each pair is {icon_key, sprite_type}; the omitted record
 * payload is unused by lookup_record_value(). Source EXE SHA-256:
 * 61df230ffb83629764f8c2656f068c6fbcfa17d5180eafb660504b6069a0906f. */
typedef struct { short icon_key, sprite_type; } FateRecordLookup;
static const FateRecordLookup f_record_lookup[129] = {
    {0, 0},
    {601, 601},
    {602, 602},
    {968, 0},
    {347, 392},
    {348, 0},
    {349, 0},
    {350, 0},
    {351, 0},
    {352, 0},
    {353, 0},
    {354, 0},
    {604, 604},
    {610, 610},
    {394, 394},
    {396, 396},
    {395, 395},
    {399, 399},
    {402, 402},
    {401, 401},
    {440, 441},
    {387, 387},
    {595, 595},
    {574, 574},
    {442, 442},
    {458, 458},
    {474, 474},
    {490, 490},
    {511, 511},
    {527, 527},
    {1305, 0},
    {812, 0},
    {816, 0},
    {820, 0},
    {823, 0},
    {548, 548},
    {574, 0},
    {564, 0},
    {507, 507},
    {508, 508},
    {509, 509},
    {854, 0},
    {851, 0},
    {848, 0},
    {509, 0},
    {507, 0},
    {508, 0},
    {590, 0},
    {589, 0},
    {603, 0},
    {586, 0},
    {578, 0},
    {883, 0},
    {942, 0},
    {945, 0},
    {948, 0},
    {951, 0},
    {954, 0},
    {947, 0},
    {1003, 0},
    {1006, 0},
    {1007, 0},
    {1001, 0},
    {1002, 0},
    {998, 0},
    {999, 0},
    {647, 643},
    {655, 645},
    {663, 644},
    {646, 646},
    {613, 671},
    {355, 0},
    {608, 0},
    {638, 0},
    {1209, 0},
    {813, 0},
    {817, 0},
    {821, 0},
    {824, 0},
    {1221, 0},
    {1225, 0},
    {1229, 0},
    {1239, 0},
    {364, 0},
    {365, 0},
    {366, 0},
    {367, 0},
    {368, 0},
    {2286, 0},
    {0, 0},
    {0, 0},
    {0, 0},
    {0, 0},
    {0, 0},
    {0, 0},
    {0, 0},
    {0, 0},
    {0, 0},
    {0, 0},
    {0, 0},
    {0, 0},
    {0, 0},
    {0, 0},
    {0, 0},
    {0, 0},
    {0, 0},
    {0, 0},
    {0, 0},
    {0, 0},
    {0, 0},
    {0, 0},
    {0, 0},
    {0, 0},
    {0, 0},
    {0, 0},
    {0, 0},
    {0, 0},
    {0, 0},
    {0, 0},
    {0, 0},
    {0, 0},
    {0, 0},
    {0, 0},
    {0, 0},
    {0, 0},
    {0, 0},
    {0, 0},
    {0, 0},
    {0, 0}
};

/* ------------------------------------------------------------------------ */
/*  Game state                                                               */
/* ------------------------------------------------------------------------ */
static long  f_x, f_y, f_z;            /* player eye position                */
static short f_ang, f_sect;
static long  f_horiz = 100;
static long  f_vz;                     /* vertical velocity (DS motion_state_62f4c) */
static short f_vertical_timer;         /* DS vertical_timer[0], eye-height bias */
static short f_vertical_water_timer;   /* DS vertical_water_timer[0], 120 Hz cadence */
static long  f_vertical_until;         /* DS vertical_until[0], deferred vertical impulse */
static short f_defer_mode_change;      /* DS entry_defer_mode_change[0] */
static short f_force_attack_frame;     /* DS entry_force_attack_frame[0] */
static long  f_entry_hit_x, f_entry_hit_y; /* DS entry_hit_x/y[0], decaying impulse */
/* Player status shown on the HUD (status_panel.asm).  Initial values from
 * board_setup.asm (health 0x3e8 tenths) and actor_initial_state.asm (primary
 * inventory counts at DS:0x2277 = 1,1,0,...; selected weapon DS:0x2be2 = 0). */
static long  f_health_tenths = 1000;   /* DS:0x6319c; initial 1000, heal cap 999 */
static int   f_player_dead;
/* F8 "god mode" in the original is an INVENTORY OVERRIDE (gameplay_update.c):
 * it saves health, items 1..7, keys, grenades and the status flag, then every
 * update refills health to 1000, enables weapons 1..3 with 250 of each ammo,
 * gives all three keys, 50 grenades and sets the status flag; turning it off
 * restores the saved values.  It does not block damage. */
static short f_inventory_override, f_prev_override, f_override_request;
static long  f_saved_health;
static short f_saved_enabled[8], f_saved_stock[8], f_saved_alt[8];
static short f_saved_icon_l, f_saved_icon_m, f_saved_icon_r;
static short f_saved_effect, f_saved_status_flag;

/* player_weapon_tail.c grenade charge: starts 0x100, +16 per frame while the
 * throw key is held; release throws at min(charge >> 8, 4). */
static unsigned short f_weapon_charge = 0x100;
static short f_effect_speed = 1;
static short f_throw_request;
/* the player "sprite" velocity used when throwing (xvel/yvel = move >> 12) */
static short f_pxvel, f_pyvel;
static void fate_refresh_inventory(void);
static void fate_throw_grenade(void);
static long  f_armor_tenths  = 0;      /* DS:0x2263,  shown /10           */
static short f_effect_count  = 0;      /* DS:0x225d  (top-left number)    */
static short f_selected_weapon = 0;    /* DS:0x2be2: active weapon slot       */
static short f_weapon_stock[8] = { 1, 1, 0, 0, 0, 0, 0, 0 };   /* primary ammo */
static short f_weapon_alt_stock[8] = { 1, 1, 0, 0, 0, 0, 0, 0 }; /* alternate */
/* Inventory grid and weapon-slot state from sprite_interaction.c.
 * The 129 original {icon_key,sprite_type} records are embedded below from the
 * hash-verified demo executable; this avoids inventing item IDs or relying on
 * DOS segmented memory at runtime. */
static short f_inventory_grid[6][6];
static short f_item_enabled[8] = { 1, 0, 0, 0, 0, 0, 0, 0 };
/* DOS inventory panel state: Return toggles cursor_mode; the original panel
 * is mouse-driven and keeps one held item while dragging between cells. */
static short f_inventory_open;
static short f_inventory_cursor_x = 99, f_inventory_cursor_y = 46;
static short f_inventory_held_item;
static short f_inventory_mouse_latched;
static long f_inventory_mouse_frac_x, f_inventory_mouse_frac_y;
static short f_selected_inventory_slot;
static short f_interaction_state[16];
static short f_status_flag;

/* record_lookups.c: first matching icon key wins, including records whose
 * sprite_type is zero. The original reports an error and returns -1 when no
 * key exists; the port stores that -1 value just as the caller does. */
static short fate_lookup_record_value(short key)
{
    int i;
    for (i = 0; i < 129; ++i)
        if (f_record_lookup[i].icon_key == key)
            return f_record_lookup[i].sprite_type;
    return -1;
}

/* sprite_interaction.c scans the 6x6 grid row-major. A full grid does not
 * consume the world sprite. */
static int fate_inventory_store_item(short icon_key)
{
    int row, col;
    short item = fate_lookup_record_value(icon_key);
    for (row = 0; row < 6; ++row)
        for (col = 0; col < 6; ++col)
            if (f_inventory_grid[row][col] == 0)
            {
                f_inventory_grid[row][col] = item;
                return 1;
            }
    return 0;
}


static int   f_wpn_state;              /* 0 idle, 1 lowering, 2 start raise, 3 raising, 4 firing */
static int   f_wpn_tile;               /* current ART tile                    */
static int   f_wpn_end_tile;           /* current animation limit              */
static int   f_wpn_pending_action;     /* 1 primary, 2 secondary               */
static int   f_wpn_displayed_weapon;   /* slot whose offsets/drawing are active */
static int   f_wpn_requested_weapon;  /* latest number-key request             */
static int   f_wpn_transition_weapon; /* weapon captured for current change    */
static int   f_wpn_frame_direction;    /* 0 = increment, -1 = decrement       */
static int   f_wpn_fire_tile;          /* projectile trigger frame             */
static int   f_wpn_projectile_type;    /* 0 melee, 1..3 projectile family      */
static int   f_primary_latched, f_secondary_latched;
static long  f_wpn_tick;               /* last_frame_tick                       */
static long  f_input_word;             /* DS:0x5ac8f                         */
static int   f_always_run;             /* DS:0x203e "toggled_word"           */
static signed char f_in_fwd, f_in_str, f_in_turn;       /* 5ac8c/8d/8e       */
static long  f_kb_fwd, f_kb_str, f_kb_turn;             /* accumulators      */
static long  f_turn_ring[17];
static int   f_turn_idx;
static long  f_mouse_dx;
/* Key icons (DS:0x2038 left, 0x203a middle, 0x203c right).  The START hook's
 * "flags |= 1" is the right icon being granted. */
static short f_icon_left, f_icon_mid, f_icon_right;

/* Registered door/lift sectors (board_setup.asm register_door_sector).  Index
 * 1..count, max 31 as in the original. */
#define FATE_MAXDOORS 31
static short f_door_ids[FATE_MAXDOORS + 1];
static short f_door_active[FATE_MAXDOORS + 1];
static long  f_door_x[FATE_MAXDOORS + 1], f_door_y[FATE_MAXDOORS + 1];
static short f_door_count;
/* Fate-RE stores each board's registered door active bits in
 * level_sector_ids[board][slot].active.  Keep the same state per board. */
static unsigned char f_level_door_state_valid[26];
static short f_level_door_count[26];
static short f_level_door_ids[26][FATE_MAXDOORS + 1];
static short f_level_door_active[26][FATE_MAXDOORS + 1];
/* Sliding-door centers are calculated once from the original MAP.  Fate-RE
 * keeps level_sector_x[] across MOD reloads; recalculating from the moved
 * wall positions makes a returning sliding door close at the wrong place. */
static long f_level_door_x[26][FATE_MAXDOORS + 1];
static long f_level_door_y[26][FATE_MAXDOORS + 1];

/* Build-style sector/wall animations (animation.c / advance_animation.c) */
#define FATE_MAXANIM 512
static long *f_animptr[FATE_MAXANIM];
static long  f_animgoal[FATE_MAXANIM], f_animvel[FATE_MAXANIM], f_animacc[FATE_MAXANIM];
static long  f_animcnt;

/* on-screen message (stand-in for select_item()'s inventory prompt) */
static char  f_msg[82];
static long  f_msg_until;
static int   f_use_held;
static short f_use_hold_wall = -1; /* player_use_motion.c: lotag-7 panel currently held */
static short f_use_heal_timer;   /* player_use_motion.c: 120-tick healing cadence */

static short f_movelist[FATE_MAXMOVING + 1];  static short f_movecount;
static short f_projectile_list[513];          static short f_projectile_count;
static short f_alt_fire, f_player_action;   /* actor system inputs (fate_actor.inc) */
static void fate_actor_blast_kill(short s);
static int  fate_apply_projectile_hit(short target, short projectile);
static int  fate_actor_projectile_hits_player(short n);
static int  fate_actor_near_position(long x, long y, int board);
static void fate_init_crushers(void);
static void fate_environment_load_board(void);
static void fate_update_crushers(void);
static void fate_crusher_toggle_sector(short sector_index);
static void fate_crusher_on_sector_entry(short sector_index);
static void fate_update_sector_triggers(void);
static short f_previous_sector = -1;
static short f_directional_view_count;
static short f_directional_view_base = -1;
static short f_directional_view_selected = -1;
/* Exact Fate globals from FATE.EXE DS:12d84..12d90. The updater at 0x37ee0
 * advances angle by scale*limit and reflects at 0/2048; the renderer consumes
 * angle and scale directly. Initial DATA values are 1024, 1, 64, 1. */
static long  f_wpn_bob_angle;
static long  f_wpn_bob_scale;
static long  f_wpn_bob_limit;
static unsigned char f_wpn_idle;
static short f_seqlist[FATE_MAXACTIVESEQ + 1]; static short f_seqcount;
typedef struct { short sprite; unsigned short encoded; } FateEvent;
static FateEvent f_events[FATE_MAXEVENTS + 1]; static short f_eventcount;
static short f_sprmap[MAXSPRITES];     /* "mapping"; -1 = no actor record    */

/* START-hook latches: DS:0x12844 guard, 0x12840 done, previous occupation */
static long  f_hook_guard, f_hook_done;
static short f_hook_prev;
static const short f_hook_sectors[16] =
    { 87, 76, 75, 74, 72, 86, 80, 79, 78, 77, 56, 57, 58, 59, 60, 159 };

/* Fate's 1995 Build engine had no clip masks: cliptype 0 simply meant "blocking
 * sprites (cstat bit 0) and walls stop you".  13Duke's newer engine reads the
 * argument as (spritemask<<16)|wallmask, so a literal 0 would make every
 * sprite non-solid.  CLIPMASK0 is the equivalent of the old cliptype 0. */
#define FATE_CLIP CLIPMASK0
/* TIMING.  The original game steps at 40 Hz: faketimerhandler.c queues one
 * input snapshot every 3 clock ticks, and game_loop.c counts the entries it
 * consumes in a frame into `ticks_per_step` (DS:0x7a994, "loop_updates").  That
 * is a STEP COUNT, normally 1 per 40 Hz update, and it multiplies the moving
 * sprite physics, projectile movement, float sprites, the actor stepper and the
 * melee/knockback code.  The port runs exactly one 40 Hz update per call, so
 * FATE_TPS is 1.  (It used to be 3, which made debris, grenades, projectiles and
 * actors three times too fast.)
 * Some code uses a literal 3 instead and must not scale with the step count:
 * doanimations (TICSPERFRAME) and the use-heal / water timers
 * (`timer = timer - 3`); that constant is FATE_TICS. */
#define FATE_TPS  1
#define FATE_TICS 3

/* ------------------------------------------------------------------------ */
/*  Audio: SDL_mixer playback of the original "sounds" archive               */
/*                                                                           */
/*  load_sound_archive.asm: the last 0x1000 bytes of the file are the index; */
/*  164 entries of 12 bytes {dword block, word length, word flags}; sample   */
/*  data starts at (block << 12).  play_sound.asm: every sample is 8-bit     */
/*  unsigned mono at 0x2b11 = 11025 Hz, 16 voice slots.  Verified against    */
/*  the demo's SOUNDS file: all 164 entries are in bounds and the data is    */
/*  centred on 128.                                                          */
/* ------------------------------------------------------------------------ */
#define FATE_NUMSOUNDS    164
#define FATE_SND_RATE     11025
#define FATE_SND_CHANNELS 16

static FILE *fate_snd_fp;
static unsigned long  fate_snd_off[FATE_NUMSOUNDS];
static unsigned short fate_snd_len[FATE_NUMSOUNDS];
static Mix_Chunk *fate_sound_chunks[FATE_NUMSOUNDS];
static Uint8      *fate_sound_bufs[FATE_NUMSOUNDS];
static int  fate_snd_failed[FATE_NUMSOUNDS];
static int  fate_audio_ready;
static int  fate_sdl_audio_subsystem;
static int  fate_mixer_open;
static int  fate_dev_freq = 22050, fate_dev_chan = 2;
static int  fate_chan_snd[FATE_SND_CHANNELS];

static void fate_audio_shutdown(void);

static int fate_open_sound_archive(void)
{
    static const char *names[] = {
        "sounds", "SOUNDS", "Sounds",
        "bin/sounds", "bin/SOUNDS", "bin/Sounds"
    };
    unsigned char idx[4096];
    long size;
    int i;

    for (i = 0; i < (int)(sizeof(names) / sizeof(names[0])) && !fate_snd_fp; i++)
        fate_snd_fp = fopen(names[i], "rb");
    if (!fate_snd_fp)
    {
        fprintf(stderr, "FATE: sound archive \"sounds\" not found; silent\n");
        return 0;
    }
    fseek(fate_snd_fp, 0, SEEK_END);
    size = ftell(fate_snd_fp);
    if (size < 4096 || fseek(fate_snd_fp, size - 4096, SEEK_SET) != 0 ||
        fread(idx, 1, 4096, fate_snd_fp) != 4096)
    {
        fprintf(stderr, "FATE: sound archive index unreadable; silent\n");
        fclose(fate_snd_fp); fate_snd_fp = NULL;
        return 0;
    }
    for (i = 0; i < FATE_NUMSOUNDS; i++)
    {
        const unsigned char *e = idx + i * 12;
        unsigned long blk = e[0] | (e[1] << 8) | ((unsigned long)e[2] << 16) |
                            ((unsigned long)e[3] << 24);
        unsigned long len = e[4] | (e[5] << 8);
        fate_snd_off[i] = blk << 12;
        fate_snd_len[i] = (fate_snd_off[i] + len <= (unsigned long)(size - 4096))
                          ? (unsigned short)len : 0;
    }
    return 1;
}

static void fate_audio_init(void)
{
    Uint16 fmt;
    int freq, chan, i;

    for (i = 0; i < FATE_NUMSOUNDS; ++i)
    { fate_sound_chunks[i] = NULL; fate_sound_bufs[i] = NULL; fate_snd_failed[i] = 0; }
    for (i = 0; i < FATE_SND_CHANNELS; ++i) fate_chan_snd[i] = -1;

    if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0)
    {
        fprintf(stderr, "FATE: SDL audio unavailable: %s\n", SDL_GetError());
        return;
    }
    fate_sdl_audio_subsystem = 1;
    if (Mix_OpenAudio(22050, AUDIO_S16SYS, 2, 1024) != 0)
    {
        fprintf(stderr, "FATE: mixer unavailable: %s\n", Mix_GetError());
        fate_audio_shutdown();
        return;
    }
    fate_mixer_open = 1;
    if (!Mix_QuerySpec(&freq, &fmt, &chan) || fmt != AUDIO_S16SYS ||
        chan < 1 || chan > 2 || freq < 8000)
    {
        fprintf(stderr, "FATE: unsupported mixer format; silent\n");
        fate_audio_shutdown();
        return;
    }
    fate_dev_freq = freq;
    fate_dev_chan = chan;
    Mix_AllocateChannels(FATE_SND_CHANNELS);
    if (!fate_open_sound_archive())
    {
        fate_audio_shutdown();
        return;
    }
    fate_audio_ready = 1;
    printf("FATE: audio ready (%d Hz, %d ch), sounds archive loaded\n", freq, chan);
}

static void fate_audio_shutdown(void)
{
    int i;
    if (fate_mixer_open) Mix_HaltChannel(-1);
    for (i = 0; i < FATE_NUMSOUNDS; ++i)
    {
        if (fate_sound_chunks[i])
        {
            if (fate_mixer_open) Mix_FreeChunk(fate_sound_chunks[i]);
            fate_sound_chunks[i] = NULL;
        }
        if (fate_sound_bufs[i]) free(fate_sound_bufs[i]);
        fate_sound_bufs[i] = NULL;
    }
    if (fate_snd_fp) { fclose(fate_snd_fp); fate_snd_fp = NULL; }
    if (fate_mixer_open) Mix_CloseAudio();
    fate_mixer_open = 0;
    if (fate_sdl_audio_subsystem) SDL_QuitSubSystem(SDL_INIT_AUDIO);
    fate_sdl_audio_subsystem = 0;
    fate_audio_ready = 0;
}

/* Read one sample from the archive and convert 8-bit/11025 Hz/mono to the
 * mixer's S16 device format with linear interpolation. */
static Mix_Chunk *fate_load_sound(int id)
{
    unsigned char *src;
    Sint16 *out;
    long len = fate_snd_len[id], frames, i;
    int c;

    if (!len || fseek(fate_snd_fp, (long)fate_snd_off[id], SEEK_SET) != 0) return NULL;
    src = (unsigned char *)malloc(len);
    if (!src) return NULL;
    if (fread(src, 1, len, fate_snd_fp) != (size_t)len) { free(src); return NULL; }

    frames = (long)(((long long)len * fate_dev_freq) / FATE_SND_RATE);
    out = (Sint16 *)malloc((size_t)frames * fate_dev_chan * sizeof(Sint16));
    if (!out) { free(src); return NULL; }
    for (i = 0; i < frames; i++)
    {
        long long pos = ((long long)i * FATE_SND_RATE << 16) / fate_dev_freq;
        long k = (long)(pos >> 16), frac = (long)(pos & 0xffff);
        long a = ((long)src[k] - 128) << 8;
        long b = (k + 1 < len) ? (((long)src[k + 1] - 128) << 8) : a;
        Sint16 v = (Sint16)(a + (((b - a) * frac) >> 16));
        for (c = 0; c < fate_dev_chan; c++) out[i * fate_dev_chan + c] = v;
    }
    free(src);
    fate_sound_bufs[id] = (Uint8 *)out;
    return Mix_QuickLoad_RAW((Uint8 *)out,
                             (Uint32)(frames * fate_dev_chan * sizeof(Sint16)));
}

/* audio_volume.c / audio_pan.asm: positional volume and pan.  x==y==0 means
 * "not positional": centre, full volume (play_sound.asm). */
static void fate_sound(long id, long x, long y, long flags)
{
    Mix_Chunk *chunk;
    int ch;

    if (!fate_audio_ready || id < 0 || id >= FATE_NUMSOUNDS) return;
    if (flags & (8 | 16)) return;                    /* silent looping slots */
    if (flags & 4)                                   /* already playing? skip */
        for (ch = 0; ch < FATE_SND_CHANNELS; ch++)
            if (fate_chan_snd[ch] == id && Mix_Playing(ch)) return;

    if (!fate_sound_chunks[id])
    {
        if (fate_snd_failed[id]) return;
        fate_sound_chunks[id] = fate_load_sound((int)id);
        if (!fate_sound_chunks[id]) { fate_snd_failed[id] = 1; return; }
    }
    chunk = fate_sound_chunks[id];

    ch = Mix_PlayChannel(-1, chunk, (flags & 1) ? -1 : 0);
    if (ch < 0 || ch >= FATE_SND_CHANNELS) return;
    fate_chan_snd[ch] = (int)id;
    Mix_Volume(ch, MIX_MAX_VOLUME);
    if (fate_dev_chan == 2) Mix_SetPanning(ch, 255, 255);

    if (x || y)
    {
        long dx = f_x - x, dy = f_y - y, kx, ky, dist, vol, pan, a;
        if (dx < 0) dx = -dx;     /* [ASSUMED] ksqrt of |delta|; see FATE-PORT.md */
        if (dy < 0) dy = -dy;
        kx = ksqrt(dx); ky = ksqrt(dy);
        dist = (kx * kx + ky * ky) * 2;
        if (dist > 32767) dist = 32767;
        vol = 32767 - dist;
        Mix_Volume(ch, (int)(vol >> 8));             /* 0..127 */

        a = (getangle(f_x - x, f_y - y) - f_ang) & 2047;
        if (a <= 1024)
        {
            pan = (a < 512) ? 32768 - (a << 6) : 32768 - ((1024 - a) << 6);
            if (pan > 32768) pan = 0;
        }
        else if (a > 1536)
        {
            pan = ((2048 - a) << 6) + 32768;
            if (pan > 65535) pan = 65535;
        }
        else
        {
            pan = (a << 6) - 32768;
            if (pan > 65535) pan = 65535;
        }
        if (fate_dev_chan == 2)                      /* [ASSUMED] pan 0 = left */
            Mix_SetPanning(ch, (Uint8)(255 - (pan >> 8)), (Uint8)(pan >> 8));
    }
}

/* text_selection.c: TEXT.DAT is a sequence of fixed 46-byte records; the
 * first four bytes are metadata and the remaining 42 bytes are the message.
 * The current project stores the loose archive in bin/, beside SOUNDS. */
#define FATE_TEXT_RECORD_SIZE 46
#define FATE_MAX_TEXT_RECORDS 64
static unsigned char fate_text_records[FATE_MAX_TEXT_RECORDS][FATE_TEXT_RECORD_SIZE];
static int fate_text_record_count;
static int fate_text_ready;

static void fate_text_init(void)
{
    static const char *names[] = { "TEXT.DAT", "text.dat", "bin/TEXT.DAT", "bin/text.dat" };
    FILE *fp = NULL;
    long size;
    int i, count;

    fate_text_ready = 0;
    fate_text_record_count = 0;
    for (i = 0; i < (int)(sizeof(names) / sizeof(names[0])) && !fp; ++i)
        fp = fopen(names[i], "rb");
    if (!fp)
    {
        fprintf(stderr, "FATE: TEXT.DAT not found; pickup messages use fallback text\n");
        return;
    }
    if (fseek(fp, 0, SEEK_END) != 0 || (size = ftell(fp)) < 0 ||
        fseek(fp, 0, SEEK_SET) != 0)
    {
        fclose(fp);
        fprintf(stderr, "FATE: TEXT.DAT could not be sized; fallback text enabled\n");
        return;
    }
    count = (int)(size / FATE_TEXT_RECORD_SIZE);
    if (count > FATE_MAX_TEXT_RECORDS) count = FATE_MAX_TEXT_RECORDS;
    if (count <= 0 || fread(fate_text_records, FATE_TEXT_RECORD_SIZE,
                            (size_t)count, fp) != (size_t)count)
    {
        fclose(fp);
        fprintf(stderr, "FATE: TEXT.DAT records unreadable; fallback text enabled\n");
        return;
    }
    fclose(fp);
    fate_text_record_count = count;
    fate_text_ready = 1;
    printf("FATE: text archive loaded (%d records)\n", count);
}

static void fate_text_shutdown(void)
{
    fate_text_ready = 0;
    fate_text_record_count = 0;
}

static void fate_activate_sector(short s);   /* sector_activation.asm, see below */

/* ------------------------------------------------------------------------ */
/*  Listed (moving) sprites  -- add_listed_sprite.c / remove_listed_sprite.c */
/* ------------------------------------------------------------------------ */
static void fate_add_listed(short s)
{
    if (f_movecount + 1 > 1023)
        puts("FATE: moving sprite list overflow");
    f_movecount++;
    sprite[s].extra |= 0x4000;
    f_movelist[f_movecount] = s;
}

static void fate_remove_sprite(short s)         /* 0x10f9f */
{
    short i;
    deletesprite(s);
    for (i = 1; i <= f_movecount; i++)
        if (f_movelist[i] == s)
        {
            f_movelist[i] = f_movelist[f_movecount];
            f_movecount--;
        }
}

static void fate_append_event(short s, unsigned short encoded)
{
    if (f_eventcount + 1 > 100) puts("FATE: sprite event overflow");
    f_eventcount++;
    f_events[f_eventcount].sprite = s;
    f_events[f_eventcount].encoded = encoded;
}

/* ------------------------------------------------------------------------ */
/*  Object sequences  -- start_sequence.c (0x11fdd), advance_sequences.c     */
/* ------------------------------------------------------------------------ */
/* Build's movesprite() (FATE.EXE 0x339b9, move_sprite.asm): moves a sprite
 * through the world with collision.  13Duke's engine does not export it. */
static long fate_movesprite(short n, long dx, long dy, long dz,
                            long ceildist, long flordist)
{
    spritetype *sp = &sprite[n];
    long daz, zoffs, retval, ceilz, ceilhit, florz, florhit;
    short dasect, cst;
    int walldist;

    if (sp->statnum >= MAXSTATUS) return -1;
    zoffs = (sp->cstat & 128) ? 0 : -((tilesizy[sp->picnum] * sp->yrepeat) << 1);
    dasect = sp->sectnum;
    daz = sp->z + zoffs;
    walldist = sp->clipdist << 2;
    {
        long x = sp->x, y = sp->y;
        retval = clipmove(&x, &y, &daz, &dasect, dx, dy, walldist, ceildist, flordist, FATE_CLIP);
        sp->x = x; sp->y = y;
    }
    if (dasect < 0) retval = -1;
    if (dasect != sp->sectnum && dasect >= 0) changespritesect(n, dasect);

    cst = sp->cstat;
    sp->cstat &= ~1;                    /* do not collide with itself */
    getzrange(sp->x, sp->y, sp->z - 1, sp->sectnum, &ceilz, &ceilhit,
              &florz, &florhit, walldist, FATE_CLIP);
    sp->cstat = cst;

    daz = sp->z + zoffs + dz;
    if (daz <= ceilz || daz > florz)
        return retval ? retval : 16384 + dasect;
    sp->z = daz - zoffs;
    return retval;
}

/* spawn_template_sprite.c: insertsprite + copy of the template fields.
 * The original does not check for a full sprite list; neither does the
 * original's caller, but this returns -1 so the port cannot index -1. */
static short fate_spawn_template(short type, long x, long y, long z, short sect)
{
    const FateSpriteTemplate *t;
    short n;
    if (type < 0 || type >= FATE_NUMTEMPLATES) return -1;
    t = &fate_templates[type];
    n = insertsprite(sect, t->statnum);
    if (n < 0) return -1;
    sprite[n].x = x; sprite[n].y = y; sprite[n].z = z;
    sprite[n].cstat = t->cstat;   sprite[n].shade = t->shade;
    sprite[n].pal = t->pal;       sprite[n].clipdist = t->clipdist;
    sprite[n].xrepeat = t->xrepeat; sprite[n].yrepeat = t->yrepeat;
    sprite[n].xoffset = t->xoffset; sprite[n].yoffset = t->yoffset;
    sprite[n].picnum = t->picnum; sprite[n].ang = t->ang;
    sprite[n].xvel = t->xvel; sprite[n].yvel = t->yvel; sprite[n].zvel = t->zvel;
    sprite[n].owner = -1;
    sprite[n].lotag = t->lotag; sprite[n].hitag = t->hitag; sprite[n].extra = t->extra;
    return n;
}

static void fate_start_sequence(short s)
{
    short seq, i, type, sect, xsign, ysign, speed, spread;
    spritetype *sp = &sprite[s];

    seq = (short)(((unsigned short)sp->lotag & 0xff00) >> 8);
    if (!seq) return;
    for (i = 1; i <= f_seqcount; i++)
        if (f_seqlist[i] == s) return;

    if (fate_seqdef[seq].sounds[0])
        fate_sound(fate_seqdef[seq].sounds[fate_rand() & 7], sp->x, sp->y, 2);

    if (f_seqcount + 1 > 511) puts("FATE: sequence list overflow");
    f_seqcount++;
    f_seqlist[f_seqcount] = s;

    if (fate_seqdef[seq].start > 0)
    {
        sp->picnum = fate_seqdef[seq].start;
        if (sp->picnum == 807 || sp->picnum == 803 || sp->picnum == 827 ||
            sp->picnum == 910 || sp->picnum == 771 || sp->picnum == 866)
        {
            sp->shade = -64;
            if (sp->owner == 1) { sp->xrepeat *= 2; sp->yrepeat *= 2; }
            if (sp->extra & 0x2000)
            {
                sp->cstat &= ~128;
                sp->z = sector[sp->sectnum].floorz;
            }
        }
        else if (sp->cstat & 128)
        {
            sp->cstat &= ~128;
            sp->z = sector[sp->sectnum].floorz;
        }
    }

    /* debris: up to 12 pieces of {template type, spread, speed, flag}
     * (start_sequence.c).  Speed 0 drops the piece at the floor; otherwise it
     * is scattered by a random offset, thrown with random velocities and
     * queued as a moving sprite.  The rand() calls keep the original order. */
    for (i = 4; i <= 51; i += 4)
    {
        short spawned;
        long px, py, pz;
        type = fate_seqdef[seq].debris[(i - 4) / 4][0];
        if (!type) return;
        xsign = (fate_rand() & 1) ? -1 : 1;
        ysign = (fate_rand() & 1) ? -1 : 1;
        sect = sp->sectnum;
        speed  = fate_seqdef[seq].debris[(i - 4) / 4][2];
        spread = fate_seqdef[seq].debris[(i - 4) / 4][1];
        spawned = fate_spawn_template(type, sp->x, sp->y, sp->z, sect);
        if (!speed)
        {
            if (spawned >= 0)
            {
                long height = (sprite[spawned].cstat & 128)
                    ? (long)tilesizy[sprite[spawned].picnum] * sprite[spawned].yrepeat * 2 : 0;
                sprite[spawned].z = sector[sect].floorz - height;
            }
        }
        else
        {
            px = (((long)(fate_rand() & 32767)) * xsign * spread) << 6;
            py = (((long)(fate_rand() & 32767)) * ysign * spread) << 6;
            pz = 0;
            if (spawned >= 0) fate_movesprite(spawned, px, py, pz, 1024, 1024);
            {
                long vx = (long)(fate_rand() & 255) * xsign * speed;
                long vy = (long)(fate_rand() & 255) * ysign * speed;
                long vz = -(long)(fate_rand() & 511) * speed;
                if (spawned >= 0)
                {
                    sprite[spawned].xvel = (short)vx;
                    sprite[spawned].yvel = (short)vy;
                    sprite[spawned].zvel = (short)vz;
                    if (fate_seqdef[seq].debris[(i - 4) / 4][3] == 1)
                        sprite[spawned].extra |= 0x8000;
                    fate_add_listed(spawned);
                }
            }
        }
    }
}

static void fate_advance_sequences(void)
{
    short i, s, seq;
    for (i = 1; i <= f_seqcount; i++)          /* quirk kept: i not re-run */
    {
        s = f_seqlist[i];
        seq = (short)(((unsigned short)sprite[s].lotag & 0xff00) >> 8);
        sprite[s].picnum++;
        if (sprite[s].picnum > fate_seqdef[seq].end)
        {
            if (fate_seqdef[seq].final)
            {
                sprite[s].lotag &= 255;
                sprite[s].picnum = fate_seqdef[seq].final;
                sprite[s].lotag |= (short)(fate_seqdef[seq].next << 8);
            }
            else
                fate_remove_sprite(s);
            f_seqlist[i] = f_seqlist[f_seqcount];
            f_seqcount--;
        }
    }
}

/* ------------------------------------------------------------------------ */
/*  Melee  -- melee_trigger.c (0x10b8f)                                      */
/* ------------------------------------------------------------------------ */
static void fate_melee(void)
{
    long hx = 0, hy = 0, hz = 0, dx, dy;
    short hs = -1, hw = -1, hsp = -1;
    long vx, vy, vz;
    int mode = f_selected_weapon & 7;       /* Fate melee_mode carries selected slot */

    f_alt_fire = 1;          /* alternate_fire_requested: lets actors take the hit */
    f_player_action = 1;     /* nearby actors hear the swing (player_action) [ASSUMED] */

    vx = sintable[(f_ang + 512) & 2047] >> 5;
    vy = sintable[f_ang & 2047] >> 5;
    vz = (100 - f_horiz) << 6;
    hitscan(f_x, f_y, f_z + 2048, f_sect, vx, vy, vz,
            &hs, &hw, &hsp, &hx, &hy, &hz, CLIPMASK1);   /* mask [ASSUMED] */
    /* Fate-RE's melee_trigger.c does not gate the near-hit test on hitsect;
     * it always evaluates the returned hit coordinates, then separately
     * checks hitsprite before starting a target sequence. */
    dx = hx - f_x;
    dy = hy - f_y;
    if (ksqrt(dx * dx + dy * dy) >= 350) return;

    switch (mode & 7)
    {
        case 0:
            fate_sound(23 + fate_rand() % 4, 0, 0, 0);
            if (fate_rand() % 2) fate_sound(15 + fate_rand() % 2, 0, 0, 0);
            break;
        case 1:
            fate_sound(23 + fate_rand() % 4, 0, 0, 0);
            break;
        default: break;
    }
    if ((fate_rand() & 3) == 1 && hsp != -1 && f_sprmap[hsp] == -1)
        fate_start_sequence(hsp);
}

/* ------------------------------------------------------------------------ */
/*  Pushing tagged sprites  -- move_listed_sprite.c (0x1351a)                */
/* ------------------------------------------------------------------------ */
static void fate_move_listed_sprite(short s, long xv, long yv)
{
    spritetype *sp = &sprite[s];
    long x, y, z, height, ceilz, ceilhit, florz, florhit;
    short sect, savedcstat;

    if ((sp->lotag & 255) != 100 || sp->zvel != 0) return;
    height = (tilesizy[sp->picnum] * sp->yrepeat) << 1;
    x = sp->x; y = sp->y; z = sp->z; sect = sp->sectnum;
    clipmove(&x, &y, &z, &sect, xv >> 1, yv >> 1,
             sp->clipdist << 1, height, height, FATE_CLIP);
    if (sect >= 0 && sect != sp->sectnum) changespritesect(s, sect);
    savedcstat = sp->cstat;
    sp->cstat &= ~1;
    getzrange(x, y, z, sect, &ceilz, &ceilhit, &florz, &florhit,
              sp->clipdist << 1, FATE_CLIP);
    sp->cstat = savedcstat;
    if (florz - height - sp->z > 0)
    {
        sp->xvel = (short)(xv >> 8);
        sp->yvel = (short)(yv >> 8);
        sp->zvel = 100;
        sp->extra |= 0x1000;
        fate_add_listed(s);
    }
    sp->x = x;
    sp->y = y;
}

/* ------------------------------------------------------------------------ */
/*  Falling / bouncing objects  -- moving_sprite_physics.asm (0x13860)       */
/*  Ported: gravity, clipmove, original fixed-point wall reflection, floor  */
/*  bounce/settle, event append, impact sequence and player blast damage.   */
/*  Actor impulse propagation from sprite_blast.c remains unported.          */
/* ------------------------------------------------------------------------ */
static long fate_wrap_sub(long a, long b)
{
    return (long)((unsigned long)a - (unsigned long)b);
}

static long fate_abs_long_value(long value)
{
    /* Matches Build klabs() on the 32-bit game target, including INT_MIN. */
    return value < 0 ? (long)(0UL - (unsigned long)value) : value;
}

/* adjust_player_status.c: positive status changes are capped at 999 tenths;
 * the board's initial value is 1000. A depleted player is not revived by a
 * pickup. The original also updates its status message/sprite; those actor
 * presentation hooks are not available in the single-player port yet. */
static void fate_heal_player(long amount)
{
    if (f_health_tenths <= 0) return;
    f_health_tenths += amount;
    if (f_health_tenths > 999) f_health_tenths = 999;
}

/* adjust_status_value.c: the damage/armor rule used by blasts and actor
 * attacks.  Difficulty divides the change (4 easy, 2 normal, 1 hard; the
 * demo's default is 2, mainmenu.c).  A health of -1 marks a dead player.
 * While armor remains, half of a (scaled) hit comes off each of armor and
 * health.  Health is capped at 1000.  The view kick the original schedules
 * for each hit (schedule_crush_view_kick) is not ported. */
static short f_difficulty_divisor = 2;

static void fate_adjust_status_value(short delta)
{
    int scaled;
    /* Fate refuses every later status adjustment once the player's status is
     * depleted.  The original stores -1 (not zero) as its dead sentinel. */
    if (f_player_dead || f_health_tenths <= 0)
    {
        f_health_tenths = -1;
        f_player_dead = 1;
        return;
    }
    if (f_difficulty_divisor < 1) f_difficulty_divisor = 1;
    scaled = (int)delta / (int)f_difficulty_divisor;
    if (f_armor_tenths > 0 && (short)scaled < 0)
    {
        int half = ((short)scaled) >> 1;
        f_health_tenths += half;
        f_armor_tenths = (short)(f_armor_tenths + half);
        if (f_armor_tenths < 0) f_armor_tenths = 0;
    }
    else
        f_health_tenths += (short)scaled;
    if (f_health_tenths > 1000) f_health_tenths = 1000;
    if (f_health_tenths <= 0)
    {
        f_health_tenths = -1;
        f_player_dead = 1;
    }
}

/* sprite_blast.c: a blast hurts the player inside a 1024-unit axis-aligned
 * box and throws every status-0 sprite tagged 100/101 in the same box.
 * The recovered float constants are 1024.0 (horizontal), 1248576.0
 * (vertical), 3.0 (limit) and -400.0 (vertical velocity). */
static void fate_apply_sprite_blast(short source)
{
    long dx = fate_wrap_sub(f_x, sprite[source].x);
    long dy = fate_wrap_sub(f_y, sprite[source].y);
    short i, next;

    if (fate_abs_long_value(dx) < 1024 && fate_abs_long_value(dy) < 1024)
    {
        fate_adjust_status_value(-400);
        fate_sound(15 + (fate_rand() & 1), 0, 0, 0);
    }
    for (i = headspritestat[0]; i >= 0; i = next)
    {
        long tx, ty;
        next = nextspritestat[i];            /* read before any status change */
        tx = fate_wrap_sub(sprite[i].x, sprite[source].x);
        ty = fate_wrap_sub(sprite[i].y, sprite[source].y);
        if (fate_abs_long_value(tx) < 1024 && fate_abs_long_value(ty) < 1024)
        {
            int tag = sprite[i].lotag & 255;
            if (tag == 100 || tag == 101)
            {
                long d = ksqrt(tx * tx + ty * ty);
                float hf, vf;
                long double vx, vy;
                if (d < 1) d = 1;
                hf = 1024.0f / (float)d;
                vf = 1248576.0f / (float)(d * d);
                if (vf > 3.0f) vf = 3.0f;
                vx = (long double)tx * hf * vf;      /* x87 extended product, */
                vy = (long double)ty * hf * vf;      /* truncated toward zero */
                sprite[i].xvel = (short)(long)vx;
                sprite[i].yvel = (short)(long)vy;
                sprite[i].zvel = (short)(long)((long double)vf * -400.0f);
                fate_start_sequence(i);
                fate_actor_blast_kill(i);
                fate_add_listed(i);
            }
            if (sprite[i].picnum == 0x154)
                fate_start_sequence(i);          /* in range, no impulse */
        }
    }
}

/* Impact objects leave the moving-sprite list but remain in the world while
 * their Fate sequence animates.  This is distinct from fate_remove_sprite(). */
static void fate_unlist_moving_sprite(short s)
{
    short j;
    for (j = 1; j <= f_movecount; ++j)
        if (f_movelist[j] == s)
        {
            f_movelist[j] = f_movelist[f_movecount];
            --f_movecount;
            break;
        }
    sprite[s].extra &= (short)~0x4000;
}

static void fate_move_sprites(void)
{
    short i = 1;
    while (i <= f_movecount)
    {
        short s = f_movelist[i];
        spritetype *sp = &sprite[s];
        long height, ret, hit = 0, florhitval = 0, savedz;
        long ceilz, ceilhit, florz, florhit;
        short sect, savedcstat;

        height = (sp->cstat & 128) ? (tilesizy[sp->picnum] * sp->yrepeat * 2) : 0;

        sp->z += sp->zvel * FATE_TPS;
        sp->zvel = (short)(sp->zvel + FATE_TPS * 100);
        sect = sp->sectnum;
        {
            long x = sp->x, y = sp->y, z = sp->z;
            ret = clipmove(&x, &y, &z, &sect,
                           ((long)sp->xvel << 9) * FATE_TPS,
                           ((long)sp->yvel << 9) * FATE_TPS,
                           sp->clipdist << 1, height, height, FATE_CLIP);
            sp->x = x; sp->y = y; sp->z = z;
        }
        if (ret)
        {
            hit = ret & 0xffff;
            if (((long)sp->xvel * sp->xvel + (long)sp->yvel * sp->yvel) >= 0x200 &&
                (hit & 0xc000) == 0x8000)             /* wall hit only */
            {
                short w = (short)(hit & 0xfff);
                long dx = wall[wall[w].point2].x - wall[w].x;
                long dy = wall[wall[w].point2].y - wall[w].y;
                unsigned int angle = (unsigned int)(getangle(dx, dy) + 512) & 2047U;
                long sin2 = ((long long)sintable[(angle + 512) & 2047] *
                             (long long)sintable[angle & 2047]) >> 13;
                long cos2 = sintable[(angle * 2 + 512) & 2047];
                /* Exact recovered Build fixed-point transform: reflect in   */
                /* the wall normal and retain one quarter of impact speed.   */
                long vx = -(long)sp->xvel;
                long vy = -(long)sp->yvel;
                sp->xvel = (short)(((long long)vy * sin2 +
                                    (long long)vx * cos2) >> 16);
                sp->yvel = (short)(((long long)vx * sin2 -
                                    (long long)vy * cos2) >> 16);
            }
        }
        if (sect >= 0 && sect != sp->sectnum) changespritesect(s, sect);

        if (sp->zvel >= 0)
        {
            savedcstat = sp->cstat;
            sp->cstat &= ~1;
            getzrange(sp->x, sp->y, sp->z, sp->sectnum, &ceilz, &ceilhit,
                      &florz, &florhit, sp->clipdist << 1, FATE_CLIP);
            sp->cstat = savedcstat;
            florhitval = florhit;
            if ((long)sp->zvel * FATE_TPS > florz - height - sp->z)
            {
                if (!hit) hit = florhitval;
                if (sp->picnum != 0x23e && sp->picnum != 0x262 && sp->picnum != 0x353)
                {
                    if ((unsigned long)florhitval >= 0xc000)
                    {
                        long r = fate_rand() & 0x7ff;
                        sp->xvel = (short)(sintable[(r + 512) & 2047] >> 4);
                        sp->yvel = (short)(sintable[r] >> 4);
                        sp->zvel = -300;
                        sp->z = florz - height;
                    }
                    else
                    {
                        long az;
                        sp->zvel = (short)(-(sp->zvel >> 1));
                        sp->z = florz - height;
                        az = sp->zvel < 0 ? -sp->zvel : sp->zvel;
                        if ((sp->lotag & 0xff00) != 0 || az <= FATE_TPS * 65)
                        {
                            if (sp->extra & 0x8000)
                                fate_remove_sprite(s);
                            else
                            {
                                sp->xvel = sp->yvel = sp->zvel = 0;
                                sp->z = florz - height;
                                sp->extra &= ~0x4000;
                                f_movelist[i] = f_movelist[f_movecount];
                                f_movecount--;
                                fate_start_sequence(s);
                            }
                        }
                    }
                }
            }
        }
        (void)savedz; (void)ceilz; (void)ceilhit;

        /* The event and impact checks run even after a removal, as in
         * moving_sprite_physics.c. */
        if (hit && (sp->hitag & 0x200))
            fate_append_event(s, (unsigned short)hit);

        if (hit &&
            (sp->picnum == 0x23e || sp->picnum == 0x262 || sp->picnum == 0x353))
        {
            if ((unsigned long)hit < 0x8000UL) sp->extra |= 0x2000;
            fate_start_sequence(s);
            fate_apply_sprite_blast(s);
            fate_unlist_moving_sprite(s);
        }

        /* Removal swaps the tail into slot i, but the loop still advances,
         * so the swapped-in sprite waits until the next update. */
        i++;
    }
}

/* ------------------------------------------------------------------------ */
/*  Doors and lifts                                                          */
/*  board_setup.asm (registration), sector_activation.asm (0x28710),         */
/*  animation.c / advance_animation.c, gameplay_update.asm (proximity),      */
/*  player_motion.asm (use key), dispatch_hit_event.asm (switches)           */
/* ------------------------------------------------------------------------ */
static int fate_getanimgoal(long *p)                  /* getanimationgoal */
{
    long i;
    for (i = f_animcnt - 1; i >= 0; i--)
        if (p == f_animptr[i]) return (int)i;
    return -1;
}

static int fate_setanim(long *p, long goal, long vel, long acc)   /* setanimation */
{
    long i, j;
    if (f_animcnt >= FATE_MAXANIM) return -1;
    j = f_animcnt;
    for (i = f_animcnt - 1; i >= 0; i--)
        if (p == f_animptr[i]) { j = i; break; }
    f_animptr[j] = p;
    f_animgoal[j] = goal;
    f_animvel[j] = vel;
    f_animacc[j] = acc;
    if (j == f_animcnt) f_animcnt++;
    return (int)j;
}

static void fate_doanimations(void)                   /* advance_animation.c */
{
    long i, j;
    for (i = f_animcnt - 1; i >= 0; i--)
    {
        j = *f_animptr[i];
        if (j < f_animgoal[i])
        { j += f_animvel[i] * FATE_TICS; if (j > f_animgoal[i]) j = f_animgoal[i]; }
        else
        { j -= f_animvel[i] * FATE_TICS; if (j < f_animgoal[i]) j = f_animgoal[i]; }
        f_animvel[i] += f_animacc[i];
        *f_animptr[i] = j;
        if (j == f_animgoal[i])
        {
            f_animcnt--;
            if (i != f_animcnt)
            {
                f_animptr[i] = f_animptr[f_animcnt];
                f_animgoal[i] = f_animgoal[f_animcnt];
                f_animvel[i] = f_animvel[f_animcnt];
                f_animacc[i] = f_animacc[f_animcnt];
            }
        }
    }
}

static int fate_is_door_tag(int t)
{
    return (t >= 6 && t <= 8) || t == 0x10 || (t >= 0x3d && t <= 0x3f) ||
           (t >= 0x47 && t <= 0x49) || (t >= 0x51 && t <= 0x53) ||
           (t >= 0xa1 && t <= 0xa3);
}

/* board_setup.asm .register_door_sector: registers each door-tagged sector
 * and stores the average of its wall points as the sector's centre. */
static void fate_register_doors(void)
{
    short s, w;
    f_door_count = 0;
    f_animcnt = 0;
    for (s = 0; s < numsectors; s++)
    {
        long sx = 0, sy = 0, n = sector[s].wallnum;
        if (!fate_is_door_tag(sector[s].lotag)) continue;
        if (f_door_count + 1 > FATE_MAXDOORS)
        { puts("FATE: too many door sectors on this board"); break; }
        f_door_count++;
        f_door_ids[f_door_count] = s;
        f_door_active[f_door_count] = 0;
        for (w = sector[s].wallptr; w < sector[s].wallptr + n; w++)
        { sx += wall[w].x; sy += wall[w].y; }
        f_door_x[f_door_count] = n ? sx / n : 0;
        f_door_y[f_door_count] = n ? sy / n : 0;
    }
    /* Restore the active bits by sector identity, not merely by array index.
     * This is the port equivalent of Fate-RE's per-board level_sector_ids. */
    if (f_level >= 0 && f_level < 26 && f_level_door_state_valid[f_level])
    {
        short i, j;
        for (i = 1; i <= f_door_count; ++i)
            for (j = 1; j <= f_level_door_count[f_level]; ++j)
                if (f_door_ids[i] == f_level_door_ids[f_level][j])
                {
                    f_door_active[i] = f_level_door_active[f_level][j];
                    f_door_x[i] = f_level_door_x[f_level][j];
                    f_door_y[i] = f_level_door_y[f_level][j];
                    break;
                }
    }
}

/* text_selection.c / select_item(): select one of TEXT.DAT's fixed records
 * and show its message for dispatch_ticks(3).  Inventory UI side effects are
 * separate and remain unported; this restores the original text behaviour. */
static void fate_select_item(int item)
{
    const char *fallback = "";
    if (fate_text_ready && item >= 0 && item < fate_text_record_count)
    {
        const unsigned char *src = fate_text_records[item] + 4;
        size_t n = 0;
        while (n < FATE_TEXT_RECORD_SIZE - 4 && src[n]) ++n;
        if (n >= sizeof(f_msg)) n = sizeof(f_msg) - 1;
        memcpy(f_msg, src, n);
        f_msg[n] = 0;
    }
    else
    {
        if (item == 15) fallback = "BLUE KEY REQUIRED";
        else if (item == 16) fallback = "RED KEY REQUIRED";
        else if (item == 17) fallback = "YELLOW KEY REQUIRED";
        else if (item == 12) fallback = "PICKED UP THE BLUE KEY";
        else if (item == 13) fallback = "PICKED UP THE RED KEY";
        else if (item == 14) fallback = "PICKED UP THE YELLOW KEY";
        else if (item == 0) fallback = "PICKED UP AMMO";
        else fallback = "ITEM COLLECTED";
        strncpy(f_msg, fallback, sizeof(f_msg) - 1);
        f_msg[sizeof(f_msg) - 1] = 0;
    }
    f_msg_until = totalclock + 360;
}

/* sprite_interaction.c refresh_inventory(): pick the highest-numbered enabled
 * weapon that still has primary or alternate ammo (fists if none).  This sets
 * `selection`, which becomes the requested weapon, so it is the autoswitch. */
static void fate_refresh_inventory(void)
{
    int slot;
    for (slot = 7; slot >= 0; slot--)
        if (f_item_enabled[slot] == 1 &&
            (f_weapon_stock[slot] > 0 || f_weapon_alt_stock[slot] > 0))
            break;
    f_selected_inventory_slot = (slot < 0) ? 0 : slot;
}

/* gameplay_update.c, first thing each update: the F8 inventory override */
static void fate_update_inventory_override(void)
{
    int slot;
    if (f_override_request > 0)
    {
        f_override_request = 0;
        f_inventory_override = (short)~f_inventory_override;
        fate_select_item(f_inventory_override == 0 ? 0x13 : 0x12);   /* GOD MODE OFF / ON */
    }
    if (f_inventory_override != f_prev_override)
    {
        f_prev_override = f_inventory_override;
        if (f_inventory_override != 0)
        {
            f_saved_health = f_health_tenths;
            for (slot = 1; slot < 8; slot++)
            {
                f_saved_enabled[slot] = f_item_enabled[slot];
                f_saved_stock[slot] = f_weapon_stock[slot];
                f_saved_alt[slot] = f_weapon_alt_stock[slot];
            }
            f_saved_icon_l = f_icon_left; f_saved_icon_m = f_icon_mid; f_saved_icon_r = f_icon_right;
            f_saved_effect = f_effect_count;
            f_saved_status_flag = f_status_flag;
        }
        else
        {
            f_health_tenths = f_saved_health;
            for (slot = 1; slot < 8; slot++)
            {
                f_item_enabled[slot] = f_saved_enabled[slot];
                f_weapon_stock[slot] = f_saved_stock[slot];
                f_weapon_alt_stock[slot] = f_saved_alt[slot];
            }
            fate_refresh_inventory();
            f_icon_left = f_saved_icon_l; f_icon_mid = f_saved_icon_m; f_icon_right = f_saved_icon_r;
            f_effect_count = f_saved_effect;
            f_status_flag = f_saved_status_flag;
        }
    }
    if (f_inventory_override != 0)
    {
        f_health_tenths = 1000;
        for (slot = 1; slot <= 3; slot++)
        {
            f_item_enabled[slot] = 1;
            f_weapon_stock[slot] = 250;
            f_weapon_alt_stock[slot] = 250;
        }
        f_icon_left = f_icon_mid = f_icon_right = 1;
        f_effect_count = 50;
        f_status_flag = 1;
    }
}


static void fate_door_ceiling(short sec, int idx, int split)
{
    long *p = &sector[sec].ceilingz;
    long cz = sector[sec].ceilingz, fz = sector[sec].floorz, g;
    int a, n;

    f_door_active[idx] ^= 1;
    a = fate_getanimgoal(p);
    if (a >= 0)
    {
        g = split ? ((cz + fz) >> 1) : fz;
        if (g == f_animgoal[a])
        {
            n = nextsectorneighborz(sec, fz, -1, -1);
            if (n < 0) return;
            g = sector[n].ceilingz;
        }
        f_animgoal[a] = g;
        f_animvel[a] = 0;
    }
    else
    {
        if (cz == fz)
        {
            n = nextsectorneighborz(sec, fz, -1, -1);
            if (n < 0) return;
            g = sector[n].ceilingz;
        }
        else g = split ? ((cz + fz) >> 1) : fz;
        fate_setanim(p, g, 0x30, 0x30);
    }
}

static void fate_door_floor(short sec, int idx, int lotag, int split)
{
    long *p = &sector[sec].floorz;
    long cz = sector[sec].ceilingz, fz = sector[sec].floorz, g;
    int a, n;

    if (lotag == 7 || lotag == 0x47 || lotag == 0x48 || lotag == 0x49)
        f_door_active[idx] ^= 1;
    a = fate_getanimgoal(p);
    if (a >= 0)
    {
        g = split ? ((cz + fz) >> 1) : cz;
        if (g == f_animgoal[a])
        {
            n = nextsectorneighborz(sec, cz, 1, 1);
            if (n < 0) return;
            g = sector[n].floorz;
        }
        f_animgoal[a] = g;
        f_animvel[a] = 0;
    }
    else
    {
        if (fz == cz)
        {
            n = nextsectorneighborz(sec, cz, 1, 1);
            if (n < 0) return;
            g = sector[n].floorz;
        }
        else g = split ? ((cz + fz) >> 1) : cz;
        fate_setanim(p, g, 0x30, 0x30);
    }
}

/* Sliding wall doors (lotag 0x10, 0xa1..0xa3): four consecutive wall points
 * move together; open when the door wall's midpoint sits on the sector
 * centre, otherwise slide back to the centre. */
static void fate_door_wall(short sec, int idx, long cx, long cy)
{
    short ws = sector[sec].wallptr, we = ws + sector[sec].wallnum;
    short found[2], i, k;

    found[0] = found[1] = -1;
    f_door_active[idx] &= ~1;
    for (i = ws; i < we; i++)
    {
        int t = wall[i].lotag;
        if (t == 6 || (t == 0x3d && f_icon_left) || (t == 0x3e && f_icon_mid) ||
            (t == 0x3f && f_icon_right))
        {
            if (found[0] == -1) found[0] = i; else found[1] = i;
        }
    }
    for (k = 0; k < 2; k++)
    {
        short w = found[k], a, b, c, prev;
        long dx, dy, delta;
        if (w < 0) continue;
        a = wall[w].point2;
        b = wall[a].point2;
        c = wall[b].point2;
        prev = w - 1;
        if (prev < ws) prev = we - 1;
        dx = wall[prev].x - wall[w].x;
        dy = wall[prev].y - wall[w].y;

        if (((wall[w].x + wall[a].x) >> 1) == cx && ((wall[w].y + wall[a].y) >> 1) == cy)
        {
            f_door_active[idx] |= 1;                      /* opening */
            if (dx)
            {
                delta = wall[c].x - wall[b].x;
                fate_setanim(&wall[w].x,    wall[w].x + delta,    0x30, 0);
                fate_setanim(&wall[prev].x, wall[prev].x + delta, 0x30, 0);
                fate_setanim(&wall[a].x,    wall[a].x + delta,    0x30, 0);
                fate_setanim(&wall[b].x,    wall[b].x + delta,    0x30, 0);
            }
            else if (dy)
            {
                delta = wall[c].y - wall[b].y;
                fate_setanim(&wall[w].y,    wall[w].y + delta,    0x30, 0);
                fate_setanim(&wall[prev].y, wall[prev].y + delta, 0x30, 0);
                fate_setanim(&wall[a].y,    wall[a].y + delta,    0x30, 0);
                fate_setanim(&wall[b].y,    wall[b].y + delta,    0x30, 0);
            }
        }
        else                                              /* closing */
        {
            if (dx)
            {
                fate_setanim(&wall[w].x,    cx,      0x30, 0);
                fate_setanim(&wall[prev].x, cx + dx, 0x30, 0);
                fate_setanim(&wall[a].x,    cx,      0x30, 0);
                fate_setanim(&wall[b].x,    cx + dx, 0x30, 0);
            }
            else if (dy)
            {
                fate_setanim(&wall[w].y,    cy,      0x30, 0);
                fate_setanim(&wall[prev].y, cy + dy, 0x30, 0);
                fate_setanim(&wall[a].y,    cy,      0x30, 0);
                fate_setanim(&wall[b].y,    cy + dy, 0x30, 0);
            }
        }
    }
}

/* sector_activation.asm activate_sector(): only sectors registered at load
 * respond.  Key-locked tags (left/middle/right icon): 3d/3e/3f ceiling,
 * 47/48/49 floor, 51/52/53 both (split), a1/a2/a3 sliding wall. */
static void fate_activate_sector(short sec)
{
    int lotag = sector[sec].lotag, hit = sector[sec].hitag & 255;
    int idx, icon = -1, have = 1, snd, split;
    long cx, cy;

    for (idx = 1; idx <= f_door_count; idx++)
        if (f_door_ids[idx] == sec) break;
    if (idx > f_door_count) return;
    cx = f_door_x[idx];
    cy = f_door_y[idx];

    /* which key does this tag need? */
    if (lotag == 0x3d || lotag == 0x47 || lotag == 0x51 || lotag == 0xa1) icon = 0;
    else if (lotag == 0x3e || lotag == 0x48 || lotag == 0x52 || lotag == 0xa2) icon = 1;
    else if (lotag == 0x3f || lotag == 0x49 || lotag == 0x53 || lotag == 0xa3) icon = 2;
    if (icon == 0) have = f_icon_left != 0;
    if (icon == 1) have = f_icon_mid != 0;
    if (icon == 2) have = f_icon_right != 0;

    /* sound 0x73..0x76 = 0x73 + active + 2*(board > 5) */
    snd = 0x73 + (f_door_active[idx] ? 1 : 0) + (f_level > 5 ? 2 : 0);
    if (icon >= 0)
    {
        if (have) fate_sound(snd, cx, cy, 2);
        else fate_select_item(icon == 0 ? 0xf : icon == 1 ? 0x10 : (f_level == 7 ? 0x18 : 0x11));
    }
    else if (hit != 2)
        fate_sound(snd, cx, cy, 2);

    split = (lotag == 8 || (lotag >= 0x51 && lotag <= 0x53));
    if (lotag == 6 || lotag == 8 || (have && (lotag == 0x3d || lotag == 0x3e ||
        lotag == 0x3f || lotag == 0x51 || lotag == 0x52 || lotag == 0x53)))
        fate_door_ceiling(sec, idx, split);
    if (lotag == 7 || lotag == 8 || (have && (lotag == 0x47 || lotag == 0x48 ||
        lotag == 0x49 || lotag == 0x51 || lotag == 0x52 || lotag == 0x53)))
        fate_door_floor(sec, idx, lotag, split);
    if (lotag == 0x10 || (have && (lotag == 0xa1 || lotag == 0xa2 || lotag == 0xa3)))
        fate_door_wall(sec, idx, cx, cy);
}

/* gameplay_update.c: hitag-1 doors open when the player OR any live actor
 * on this board is within 1500 units of the registered sector centre, and
 * close again once all of them leave. */
static void fate_update_doors(void)
{
    int i;
    for (i = 1; i <= f_door_count; i++)
    {
        short s = f_door_ids[i];
        int near_ = 0;
        long dx = f_door_x[i] - f_x, dy = f_door_y[i] - f_y;
        if ((sector[s].hitag & 255) != 1) continue;
        if (dx < 0) dx = -dx;
        if (dy < 0) dy = -dy;
        if (dx < 0x5dc && dy < 0x5dc) near_ = 1;
        if (!near_ && fate_actor_near_position(f_door_x[i], f_door_y[i], f_level))
            near_ = 1;
        if (near_) { if (f_door_active[i] == 0) fate_activate_sector(s); }
        else if (f_door_active[i] == 1) fate_activate_sector(s);
    }
}

/* dispatch_hit_event.c: sector hitags compare as full 16-bit values; sprite
 * hitags compare by low byte. Fate-RE routes classified crusher sectors to
 * trigger_tagged_crushers(); this port uses the 100..114 lotag family as the
 * current classifier and still lacks the complete board-specific router. */
static void fate_dispatch_hit(int hit)
{
    short i;
    /* dispatch_hit_event.c compares the complete 16-bit sector hitag.
     * Only the sprite hit list uses a low-byte comparison. */
    for (i = 0; i < numsectors; i++)
        if (sector[i].hitag == hit)
        {
            if (sector[i].lotag >= 100 && sector[i].lotag <= 114)
                fate_crusher_toggle_sector(i); /* trigger_tagged_crushers.c */
            else
                fate_activate_sector(i);
        }
    for (i = 0; i < MAXSPRITES; i++)
        if (sprite[i].statnum < MAXSTATUS && (sprite[i].hitag & 255) == (hit & 255) &&
            (sprite[i].lotag & 0xff00))
            fate_start_sequence(i);
}

/* player_activation_motion.c: neartag within 1024, tag search 3. Direct
 * sector activation is allowed only when the hitag low byte is zero. */
static void fate_use(void)
{
    short ns = -1, nw = -1, nsp = -1;
    long nd = 0;
    neartag(f_x, f_y, f_z, f_sect, f_ang, &ns, &nw, &nsp, &nd, 1024, 3);
    if (ns == -1 && (sector[f_sect].lotag | (sector[f_sect].hitag & 255)))
        ns = f_sect;
    /* player_activation_motion.c activates the nearby sector directly only
     * when the low byte of its hitag is zero. Tagged crushers are triggered
     * by switch dispatch (dispatch_hit_event.c), not by direct Use. */
    if (ns >= 0 && ns < numsectors && (sector[ns].hitag & 255) == 0)
        fate_activate_sector(ns);

    /* player_use_motion.c: lotag 7 is a hold-to-use healing panel.  The
     * visible face changes 90 -> 91 while the use key is held; the release
     * path restores whichever wall plane carried the active tile. */
    if (nw >= 0 && wall[nw].lotag == 7)
    {
        if (wall[nw].overpicnum == 90)
        {
            wall[nw].overpicnum = 91;
            f_use_hold_wall = nw;
        }
        else if (wall[nw].picnum == 90)
        {
            wall[nw].picnum = 91;
            f_use_hold_wall = nw;
        }
    }
    else if (nw >= 0 && wall[nw].lotag == 2)         /* wall switch */
    {
        short pic = wall[nw].overpicnum;
        fate_dispatch_hit(wall[nw].hitag);
        if (pic == 0x568) wall[nw].overpicnum = 0x567;
        else if (pic == 0x567) wall[nw].overpicnum = 0x568;
    }
    if (nsp >= 0 && sprite[nsp].lotag == 4)          /* sprite switch */
    {
        short pic = sprite[nsp].picnum;
        fate_dispatch_hit(sprite[nsp].hitag & 255);
        if (pic == 0x568) sprite[nsp].picnum = 0x567;
        else if (pic == 0x567) sprite[nsp].picnum = 0x568;
        else if (pic == 0x3aa)                         /* one-shot key switch */
        {
            fate_sound(0xa0, 0, 0, 0);
            sprite[nsp].picnum = 0x3ab;
            ((unsigned char *)&sprite[nsp].lotag)[0] = 0;
            ((unsigned char *)&sprite[nsp].hitag)[0] = 0;
        }
    }
}

/* player_use_motion.c: while a lotag-7 panel is held, status is restored by
 * two tenths every 120 timer ticks.  The timer is intentionally retained
 * between uses, as in the original per-player use_heal_timer word. */
static void fate_update_use_hold(void)
{
    if (f_use_hold_wall < 0 || f_use_hold_wall >= numwalls) return;
    f_use_heal_timer = (short)(f_use_heal_timer - FATE_TICS);
    while (f_use_heal_timer < 0)
    {
        f_use_heal_timer = (short)(f_use_heal_timer + 120);
        fate_heal_player(2);
    }
}

static void fate_release_use_hold(void)
{
    short w = f_use_hold_wall;
    if (w >= 0 && w < numwalls)
    {
        if (wall[w].overpicnum == 91) wall[w].overpicnum = 90;
        else if (wall[w].picnum == 91) wall[w].picnum = 90;
    }
    f_use_hold_wall = -1;
}

/* ------------------------------------------------------------------------ */
/*  START map hook  -- start_hook.c (0x1e5d1..0x1e73a), docs/START-HOOK.md   */
/* ------------------------------------------------------------------------ */
static void fate_start_hook(void)
{
    short i, s, cur;
    unsigned short enc;

    if (!f_hook_guard)
        for (i = 0; i < 16; i++) sector[f_hook_sectors[i]].lotag = 0;

    /* The original tests whether sector 150's sprite list is non-empty. The
     * player is a sprite there, so standing on the plate counts; the port has
     * no world sprite for the player, so count the player's sector as well. */
    cur = 0;
    if (numsectors > 150)
    {
        for (i = headspritesect[150]; i >= 0; i = nextspritesect[i]) cur = 1;
        if (f_sect == 150) cur = 1;
    }

    if (f_hook_prev != cur)
    {
        f_hook_prev = cur;
        fate_sound(156, 0, 0, 0);
        for (i = 0; i < 16; i++)
        {
            sector[f_hook_sectors[i]].lotag = 6;
            fate_activate_sector(f_hook_sectors[i]);
            sector[f_hook_sectors[i]].lotag = 0;
        }
    }

    if (!f_hook_done)
        for (i = 1; i <= f_eventcount; i++)
        {
            s = f_events[i].sprite;
            enc = f_events[i].encoded;
            if (enc < 32768 && (unsigned short)(enc - 16384) == 93 &&
                sprite[s].picnum == 527)
            {
                fate_remove_sprite(s);
                f_hook_done = 1;
                f_icon_right |= 1;
                if (numwalls > 761) wall[761].picnum = 1673;
            }
        }
}

/* ------------------------------------------------------------------------ */
/*  Input -- collect_input.asm (0x2d51a), keyboard half.  Default scancodes  */
/*  are copied from key_binding_defaults.asm and its captions: Right Alt is  */
/*  strafe modifier, comma/period strafe, A jump, Space use, Ctrl/Left Alt   */
/*  primary/secondary weapon.  Configurable rebinding is not ported yet.     */
/* ------------------------------------------------------------------------ */
#define FATE_STRAFE_STEP   8           /* 3*step = 24; DS:0x13ba3 [ASSUMED]  */
#define FATE_STRAFE_LIMIT  127         /* DS:0x13b9f [ASSUMED]               */

static long fate_clamp(long v, long lo, long hi)
{ return v < lo ? lo : (v > hi ? hi : v); }

static void fate_decay(long *v, long d)
{
    if (*v < 0) { *v += d; if (*v > 0) *v = 0; }
    else if (*v > 0) { *v -= d; if (*v < 0) *v = 0; }
}

static void fate_collect_input(void)
{
    int strafe_mod = KB_KeyPressed(sc_RightAlt);
    int left  = KB_KeyPressed(sc_LeftArrow);
    int right = KB_KeyPressed(sc_RightArrow);
    long acc = FATE_STRAFE_STEP * 4 - FATE_STRAFE_STEP;      /* 24 */

    f_input_word = 0;
    if (KB_KeyPressed(sc_A))       f_input_word |= 0x01;     /* jump   */
    if (KB_KeyPressed(sc_Z))       f_input_word |= 0x02;     /* crouch */
    if (KB_KeyPressed(sc_PgUp))    f_input_word |= 0x04;     /* look up   */
    if (KB_KeyPressed(sc_PgDn))    f_input_word |= 0x08;     /* look down */
    if (KB_KeyPressed(sc_LeftShift)) f_input_word |= 0x100;  /* run    */

    if (!strafe_mod)
    {
        if (left)  f_kb_turn = fate_clamp(f_kb_turn - 0x30, -0x80, 0x7f);
        if (right) f_kb_turn = fate_clamp(f_kb_turn + 0x30, -0x80, 0x7f);
    }
    else
    {
        if (left)  f_kb_str = (f_kb_str + acc < FATE_STRAFE_LIMIT) ? f_kb_str + acc : FATE_STRAFE_LIMIT;
        if (right) f_kb_str = (f_kb_str - acc > -FATE_STRAFE_LIMIT) ? f_kb_str - acc : -FATE_STRAFE_LIMIT;
    }
    if (KB_KeyPressed(sc_UpArrow))   f_kb_fwd = fate_clamp(f_kb_fwd + 12, -0x80, 0x7f);
    if (KB_KeyPressed(sc_DownArrow)) f_kb_fwd = fate_clamp(f_kb_fwd - 12, -0x80, 0x7f);
    if (KB_KeyPressed(sc_Comma))
        f_kb_str = (f_kb_str + acc < FATE_STRAFE_LIMIT) ? f_kb_str + acc : FATE_STRAFE_LIMIT;
    if (KB_KeyPressed(sc_Period))
        f_kb_str = (f_kb_str - acc > -FATE_STRAFE_LIMIT) ? f_kb_str - acc : -FATE_STRAFE_LIMIT;

    /* Default action 22 is RUN LOCK (R); action 12 centres the view (Home). */
    if (KB_KeyPressed(sc_R))
    {
        KB_ClearKeyDown(sc_R);
        f_always_run = !f_always_run;
    }
    if (KB_KeyPressed(sc_Home))
    {
        KB_ClearKeyDown(sc_Home);
        f_horiz = 100;
    }

    fate_decay(&f_kb_turn, 0x24);
    fate_decay(&f_kb_str, 6);
    fate_decay(&f_kb_fwd, 6);

    f_in_fwd  = (signed char)fate_clamp(f_kb_fwd, -0x78, 0x77);
    f_in_str  = (signed char)fate_clamp(f_kb_str, -0x78, 0x77);
    f_in_turn = (signed char)fate_clamp(f_kb_turn, -0x70, 0x6f);
}

/* player_vertical_motion.c / player_z_motion.c: vertical physics at the
 * original 40 Hz player cadence. The vertical timer and deferred impulse are
 * separate from the 120 Hz game clock; the latter is compared with totalclock.
 * Water sectors (lotag 4) use the recovered shallow-water target and current. */
static long fate_abs_long_value(long value);

static void fate_update_vertical_motion(long ceilz, long florz, long florhit,
                                        int running, int jump, int crouch)
{
    long target = florz - 0x2400 + ((long)f_vertical_timer << 8);
    long clock = totalclock;

    if (sector[f_sect].lotag == 4 && (florhit & 0xc000L) != 0xc000L)
    {
        target -= 0x800;
        if (f_z >= florz - 0xa00)
        {
            long x = f_x, y = f_y, z = f_z;
            short sect = f_sect;
            clipmove(&x, &y, &z, &sect, -0xc000L, -0xc000L,
                     128, 1024, 1024, FATE_CLIP);
            f_x = x; f_y = y; f_z = z;
            if (sect >= 0 && sect < numsectors) f_sect = sect;

            /* One cadence unit is three 120 Hz timer ticks. Fate adds 120
             * and emits water.wav for each wrap. The demo package has no
             * water.wav asset, so the timer is preserved but no fake effect
             * ID is substituted here. */
            if (f_vertical_water_timer >= 0)
                f_vertical_water_timer = (short)(f_vertical_water_timer - FATE_TICS);
            while (f_vertical_water_timer < 0)
                f_vertical_water_timer = (short)(f_vertical_water_timer + 120);
        }
    }

    if (target < ceilz + 0x1000)
        target = (ceilz + florz) >> 1;

    if (clock < f_vertical_until)
    {
        if (jump)
        {
            f_vz -= 0xc0;
            if (running) f_vz -= 0xc0;
        }
        if (crouch)
        {
            f_vz += 0xc0;
            if (running) f_vz += 0xc0;
        }
        f_vz -= (f_vz >> 2);
        if (f_vz > 0) --f_vz;
        else if (f_vz < 0) ++f_vz;
    }
    else
    {
        if (jump && florz - 0x2400 <= f_z)
        {
            target -= 0x2000;
            if (running) target -= 0x2000;
        }
        if (crouch)
        {
            target += 0xc00;
            if (running) target += 0xc00;
        }
        if (target > f_z) f_vz += 0x60;
        else f_vz = ((target - f_z) * 3) >> 5;
    }

    /* player_z_motion.c: integrate exactly once; its recovered clamp is to
     * the Build sector floor only. Do not add a second getzrange clamp here. */
    f_z = (long)((unsigned long)f_z + (unsigned long)f_vz);
    /* player_pose_motion.c applies the live getzrange limits after the
     * player_z_motion integration: floor clearance first, then ceiling, then
     * the packed sector floor as a final safety limit. */
    if (f_z > florz - 0x400)
    {
        f_z = florz - 0x400;
        f_vz = 0;
    }
    if (f_z < ceilz + 0x400)
    {
        f_z = ceilz + 0x400;
        f_vz = 0;
    }
    if (f_z > sector[f_sect].floorz - 0x400)
        f_z = sector[f_sect].floorz - 0x400;

    /* Tail of player_z_motion.c: consume and decay any deferred hit vector.
     * Actor integration will become the producer of these two fields. */
    if (f_entry_hit_x != 0 || f_entry_hit_y != 0)
    {
        f_defer_mode_change = 1;
        f_entry_hit_x -= (f_entry_hit_x >> 3);
        f_entry_hit_y -= (f_entry_hit_y >> 3);
        if (fate_abs_long_value(f_entry_hit_x) < 0x1000) f_entry_hit_x = 0;
        if (fate_abs_long_value(f_entry_hit_y) < 0x1000) f_entry_hit_y = 0;
        f_vertical_timer = 0;
    }
    else if (fate_abs_long_value(f_vz) < 0x14)
    {
        f_defer_mode_change = 0;
        f_vertical_timer = 0;
    }
}

/* ------------------------------------------------------------------------ */
/*  Player motion  -- player_motion.asm (0x2b3ed), docs/GAMEPLAY.md          */
/* ------------------------------------------------------------------------ */
static void fate_player_motion(void)
{
    long run = (f_input_word & 0x100) != 0;
    long scale = (f_always_run || run) ? 8 : 4;
    long xv = 0, yv = 0, ret;
    long ceilz, ceilhit, florz, florhit;

    f_pxvel = f_pyvel = 0;           /* player sprite xvel/yvel: 0 unless moving cleanly */
    if (f_defer_mode_change)
    {
        /* player_z_motion.c: process the decaying actor-hit vector before
         * ordinary keyboard motion, then continue through shared geometry. */
        ret = clipmove(&f_x, &f_y, &f_z, &f_sect,
                       f_entry_hit_x, f_entry_hit_y,
                       128, 1024, 1024, FATE_CLIP);
        f_force_attack_frame = (short)ret;
    }
    else if (f_in_fwd || f_in_str)
    {
        if (f_in_fwd)
        {
            long f = f_in_fwd * scale;
            xv = (f * sintable[(f_ang + 512) & 2047]) >> 3;
            yv = (f * sintable[f_ang & 2047]) >> 3;
        }
        if (f_in_str)
        {
            long s = f_in_str * scale;
            xv += (s * sintable[f_ang & 2047]) >> 2;
            yv += (s * sintable[(f_ang + 1536) & 2047]) >> 2;
        }
        /* radius 128, ceiling 3000, floor 5000 */
        ret = clipmove(&f_x, &f_y, &f_z, &f_sect, xv, yv, 128, 3000, 5000, FATE_CLIP);
        if (!ret) { f_pxvel = (short)(xv >> 12); f_pyvel = (short)(yv >> 12); }
        if (ret && (ret & 0xffff) >= 0xc000)
            fate_move_listed_sprite((short)((ret & 0xffff) - 0xc000), xv, yv);
    }

    pushmove(&f_x, &f_y, &f_z, &f_sect, 128, 1024, 1024, FATE_CLIP);
    getzrange(f_x, f_y, f_z, f_sect, &ceilz, &ceilhit, &florz, &florhit, 127, FATE_CLIP);

    /* turning: +-30 (+-50 running) through a 17-sample average */
    if (f_in_turn)
    {
        long t = (f_in_turn > 0) ? 30 : -30;
        long sum = 0;
        int k;
        if (f_input_word & 0x100) t += (t > 0) ? 20 : -20;
        if (++f_turn_idx > 16) f_turn_idx = 0;
        f_turn_ring[f_turn_idx] = t;
        for (k = 0; k <= 16; k++) sum += f_turn_ring[k];
        f_ang = (short)((f_ang + sum / 17) & 2047);
    }
    else
        memset(f_turn_ring, 0, sizeof(f_turn_ring));

    /* mouse: dx - dx/4 [ASSUMED scaling] */
    f_ang = (short)((f_ang + (f_mouse_dx - (f_mouse_dx >> 2))) & 2047);
    f_mouse_dx = 0;

    if ((f_input_word & 8) && f_horiz > 0)   f_horiz -= 4;
    if ((f_input_word & 4) && f_horiz < 200) f_horiz += 4;

    /* Vertical target, jump/crouch impulse, deferred impulse damping, and
     * shallow-water movement are ported separately from horizontal physics. */
    fate_update_vertical_motion(ceilz, florz, florhit,
                                (f_input_word & 0x100) != 0,
                                (f_input_word & 1) != 0,
                                (f_input_word & 2) != 0);
}

/* ------------------------------------------------------------------------ */
/*  Board setup  -- board_setup.asm: tagged object initialization            */
/* ------------------------------------------------------------------------ */
static void fate_init_board_sprites(int modified)
{
    int i;
    for (i = 0; i < MAXSPRITES; i++)
    {
        f_sprmap[i] = -1;
        if (sprite[i].statnum >= MAXSTATUS) continue;
        if (!modified && (sprite[i].lotag & 255) == 100)
        {
            /* board_loader.c performs this transform only on the original
             * MAP. A MOD already contains the centred Z/cstat values; doing
             * it again on a revisit sinks the movable object. */
            sprite[i].z -= (long)sprite[i].yrepeat * tilesizy[sprite[i].picnum] * 2;
            sprite[i].cstat |= 0x181;
        }
    }
}

/* ------------------------------------------------------------------------ */
/*  Frame                                                                    */
/* ------------------------------------------------------------------------ */
static int f_overlay = 0;

/* Menu text (draw_menu_text.asm, 0x386d3).  Values read from FATE.EXE's DS
 * tables at 0x12de8 / 0x12df4 / 0x12e0c:
 *     size            0        1        2
 *     zoom         0x10000  0x10000  0x8000
 *     advance          8       13       8
 *     line spacing    10       16       8
 * Every main-menu record has size 1.  Size 1 glyphs come from the character
 * class table (DS 0x1f20): letters -> tile ch+0x7c4 (lower case maps to blank
 * tiles, so menu text is upper case), digits -> ch+0x7c9, anything else (the
 * space) draws nothing but still advances.  Glyphs are drawn with dastat 0x12:
 * top-left anchored, ART hotspot offsets ignored, constant advance. */
#define FATE_MENU_ADVANCE 13
#define FATE_MENU_SPACING 16

static short fate_menu_glyph(unsigned char ch)
{
    if ((ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z')) return (short)(ch + 0x7c4);
    if (ch >= '0' && ch <= '9') return (short)(ch + 0x7c9);
    return 0;
}

static void fate_draw_menu_text(int x, int y, const char *text, signed char shade)
{
    int i;
    for (i = 0; text[i]; ++i)
    {
        short tile = fate_menu_glyph((unsigned char)text[i]);
        if (tile && tilesizx[tile] > 0)
            rotatesprite((long)x << 16, (long)y << 16, 65536, 0, tile, shade, 0, 0x12,
                         0, 0, xdim - 1, ydim - 1);
        x += FATE_MENU_ADVANCE;
    }
}

/* draw_menu_entries.asm: centred at x=160 (len*advance >> 1) */
static void fate_draw_menu_centered(int y, const char *text, signed char shade)
{
    fate_draw_menu_text(160 - ((int)strlen(text) * FATE_MENU_ADVANCE >> 1), y, text, shade);
}

/* status_panel.asm (0x1067a).  Everything is in 320x200 logical coordinates:
 *   panel tiles 0x828 at (5,4) and 0x82c at (262,4);
 *   numbers (draw_small_tile_text, glyph tile = '0'..'9' + 0x7c9):
 *     (27,17)  status_left_value   effect counter     shade -1
 *     (27,35)  stock[selected weapon] (0 if none)     shade +1
 *     (284,17) armor  = left_tenths  / 10             shade -1
 *     (284,35) health = right_tenths / 10             shade +1
 *   key icons 0x82a (9,6), 0x829 (26,6), 0x82b (42,6) when owned.
 * Negative values are shown as 0.  The original passes dastat 0x82/0x92; bit
 * 0x80 (redraw on every page) is dropped because this engine would queue it.
 * Glyph advance is the constant 8 read from DS 0x12df4[0] in FATE.EXE. */
static void fate_draw_number(int x, int y, long value, int shade)
{
    char buf[16];
    int i;
    if (value < 0) value = 0;
    sprintf(buf, "%ld", value);
    for (i = 0; buf[i]; i++)
    {
        short tile;
        if (buf[i] < '0' || buf[i] > '9') continue;
        tile = (short)(buf[i] + 0x7c9);
        rotatesprite((long)x << 16, (long)y << 16, 65536, 0, tile, (signed char)shade, 0,
                     0x12, 0, 0, xdim - 1, ydim - 1);
        x += 8;                                  /* frame_state_12df4[0] */
    }
}

static void fate_draw_icon(int x, int y, short tile)
{
    rotatesprite((long)x << 16, (long)y << 16, 65536, 0, tile, 0, 0, 2,
                 0, 0, xdim - 1, ydim - 1);
}

static void fate_draw_status_panel(void)
{
    long stock = 0;
    fate_draw_icon(5, 4, 0x828);
    fate_draw_icon(262, 4, 0x82c);

    if (f_selected_weapon >= 0 && f_selected_weapon < 8)
        stock = f_weapon_stock[f_selected_weapon];
    fate_draw_number(27, 4 + 13, f_effect_count, -1);
    fate_draw_number(27, 4 + 31, stock, 1);
    fate_draw_number(284, 4 + 13, f_armor_tenths / 10, -1);
    fate_draw_number(284, 4 + 31, f_health_tenths / 10, 1);

    if (f_icon_left)  fate_draw_icon(9, 4 + 2, 0x82a);
    if (f_icon_mid)   fate_draw_icon(26, 4 + 2, 0x829);
    if (f_icon_right) fate_draw_icon(42, 4 + 2, 0x82b);
}

/* Fate-RE inventory_panel_setup.c / inventory_panel_grid.c layout:
 * panel tile 0x82d at (61,4); six columns begin at x=84 with 31-pixel
 * spacing; six rows begin at y=31 with 32-pixel spacing. Cell/highlight/
 * cursor tiles are the exact DOS tiles 0x190, 0x17c and 0x174. The input
 * path retains DOS's mouse-drag model; keyboard arrows/Enter are added as a
 * port accessibility fallback without changing the saved grid format. */
static void fate_draw_inventory_panel(void)
{
    int row, col;
    int clip_left = (60 * xdim) / 320;
    int clip_top = (12 * ydim) / 200;
    int clip_right = (253 * xdim) / 320;
    int clip_bottom = (199 * ydim) / 200;
    rotatesprite(61L << 16, 4L << 16, 65536, 0, 0x82d, 0, 0, 0x12,
                 0, 0, xdim - 1, ydim - 1);
    for (row = 0; row < 6; ++row)
        for (col = 0; col < 6; ++col)
        {
            int x = 84 + col * 31;
            int y = 31 + row * 32;
            int selected = (f_inventory_cursor_x >= x && f_inventory_cursor_x < x + 31 &&
                            f_inventory_cursor_y >= y && f_inventory_cursor_y < y + 32);
            short cell_tile = selected ? 0x17c : 0x190;
            rotatesprite((long)x << 16, (long)y << 16, 65536, 0, cell_tile, 0, 0, 2,
                         clip_left, clip_top, clip_right, clip_bottom);
            if (f_inventory_grid[row][col] > 0 && f_inventory_grid[row][col] < MAXTILES &&
                tilesizx[f_inventory_grid[row][col]] > 0)
                rotatesprite((long)x << 16, (long)y << 16, 65536, 0,
                             f_inventory_grid[row][col], 0, 0, 2,
                             clip_left, clip_top, clip_right, clip_bottom);
        }
    if (f_inventory_held_item > 0 && f_inventory_held_item < MAXTILES &&
        tilesizx[f_inventory_held_item] > 0)
        rotatesprite((long)f_inventory_cursor_x << 16,
                     (long)f_inventory_cursor_y << 16, 65536, 0,
                     f_inventory_held_item, 0, 0, 2,
                     clip_left, clip_top, clip_right, clip_bottom);
    rotatesprite((long)f_inventory_cursor_x << 16,
                 (long)f_inventory_cursor_y << 16, 65536, 0,
                 0x174, 0, 0, 2, clip_left, clip_top, clip_right, clip_bottom);
}

static void fate_inventory_click(void)
{
    int col, row;
    short *cell;
    if (f_inventory_cursor_x < 84 || f_inventory_cursor_x >= 84 + 6 * 31 ||
        f_inventory_cursor_y < 31 || f_inventory_cursor_y >= 31 + 6 * 32)
        return;
    col = (f_inventory_cursor_x - 84) / 31;
    row = (f_inventory_cursor_y - 31) / 32;
    if (col < 0 || col >= 6 || row < 0 || row >= 6) return;
    cell = &f_inventory_grid[row][col];
    if (f_inventory_held_item == 0)
    {
        if (*cell == 0) return;
        f_inventory_held_item = *cell;
        *cell = 0;
    }
    else
    {
        short displaced = *cell;
        *cell = f_inventory_held_item;
        f_inventory_held_item = displaced;
    }
    fate_sound(13, 0, 0, 0);
}

static void fate_inventory_mouse_update(short dx, short dy, short buttons)
{
    long move_x, move_y, x, y;
    /* Preserve sub-logical-pixel movement at 640x480 and other high modes. */
    f_inventory_mouse_frac_x += xdim > 0 ? ((long)dx * 320L * 256L) / xdim : (long)dx * 256L;
    f_inventory_mouse_frac_y += ydim > 0 ? ((long)dy * 200L * 256L) / ydim : (long)dy * 256L;
    move_x = f_inventory_mouse_frac_x / 256L;
    move_y = f_inventory_mouse_frac_y / 256L;
    f_inventory_mouse_frac_x -= move_x * 256L;
    f_inventory_mouse_frac_y -= move_y * 256L;
    x = f_inventory_cursor_x + move_x;
    y = f_inventory_cursor_y + move_y;
    if (x < 60) { x = 60; f_inventory_mouse_frac_x = 0; }
    if (x > 253) { x = 253; f_inventory_mouse_frac_x = 0; }
    if (y < 12) { y = 12; f_inventory_mouse_frac_y = 0; }
    if (y > 199) { y = 199; f_inventory_mouse_frac_y = 0; }
    f_inventory_cursor_x = (short)x;
    f_inventory_cursor_y = (short)y;
    if ((buttons & 1) && !f_inventory_mouse_latched)
        fate_inventory_click();
    f_inventory_mouse_latched = (short)((buttons & 1) != 0);
}

static void fate_inventory_keyboard_update(void)
{
    if (KB_KeyPressed(sc_Escape))
    {
        KB_ClearKeyDown(sc_Escape);
        f_inventory_open = 0;
        f_inventory_mouse_latched = 0;
        f_inventory_mouse_frac_x = f_inventory_mouse_frac_y = 0;
        return;
    }
    if (KB_KeyPressed(sc_LeftArrow))
    {
        KB_ClearKeyDown(sc_LeftArrow);
        f_inventory_cursor_x = (short)(f_inventory_cursor_x - 31);
        if (f_inventory_cursor_x < 99) f_inventory_cursor_x = 99;
    }
    if (KB_KeyPressed(sc_RightArrow))
    {
        KB_ClearKeyDown(sc_RightArrow);
        f_inventory_cursor_x = (short)(f_inventory_cursor_x + 31);
        if (f_inventory_cursor_x > 239) f_inventory_cursor_x = 239;
    }
    if (KB_KeyPressed(sc_UpArrow))
    {
        KB_ClearKeyDown(sc_UpArrow);
        f_inventory_cursor_y = (short)(f_inventory_cursor_y - 32);
        if (f_inventory_cursor_y < 46) f_inventory_cursor_y = 46;
    }
    if (KB_KeyPressed(sc_DownArrow))
    {
        KB_ClearKeyDown(sc_DownArrow);
        f_inventory_cursor_y = (short)(f_inventory_cursor_y + 32);
        if (f_inventory_cursor_y > 191) f_inventory_cursor_y = 191;
    }
    if (KB_KeyPressed(sc_Space))
    {
        KB_ClearKeyDown(sc_Space);
        fate_inventory_click();
    }
}

/* Fate's recovered weapon_animation.c / level_animation_data.c tables.
 * The DOS input_actions.c uses number keys 1..4 to request slots 0..3.
 * Slots 4..7 have no recovered weapon definitions in level_animation_data.c.
 */
typedef struct FateWeaponAnimation {
    short base_tile, ready_tile;
    short lower_start, lower_end;
    short primary_start, primary_end, primary_fire, primary_projectile;
    short secondary_start, secondary_end, secondary_fire, secondary_projectile;
} FateWeaponAnimation;

static const FateWeaponAnimation fate_weapon_animations[4] = {
    {    0,    0,    0,    0, 1057, 1059, 1057, 0, 1053, 1055, 1053, 0 },
    { 1033, 1035, 1036, 1038, 1039, 1041, 1040, 2, 1042, 1050, 1048, 0 },
    { 1021, 1024, 1025, 1027, 1029, 1032, 1030, 1,    0,    0,    0, 0 },
    { 1067, 1069, 1069, 1067, 1073, 1073, 1073, 3, 1070, 1072, 1070, 1 }
};

/* Frame offsets are copied from Fate-RE level_animation_data.c's
 * weapon_frame_tail. Slot 0's first X is board7_trigger_sectors[15] = 159.
 * The old port used zero there, which misplaced the first secondary-fist frame.
 */
static const short fate_weapon_offsets[4][18][2] = {
    {
        {159,106}, {202,108}, {253,124}, {0,0}, {25,109}, {0,133}, {12,160}
    },
    {
        {191,175}, {160,160}, {142,144}, {141,157}, {146,170}, {150,183},
        {149,137}, {151,122}, {144,142}, {157,183}, {115,45}, {59,0},
        {0,0}, {40,38}, {57,136}, {0,0}, {0,0}, {142,167}
    },
    {
        {155,186}, {147,157}, {138,147}, {126,130}, {138,147}, {147,157},
        {155,186}, {0,0}, {131,110}, {136,135}, {135,131}, {133,133}
    },
    {
        {140,166}, {0,146}, {0,131}, {0,116}, {0,98}, {0,124},
        {0,126}, {0,140}
    }
};

/* player_projectile.c / projectile_update.c.
 * Fate's projectile families are actual world sprites, not a hitscan attack:
 *   type 1 -> tile 0x31d, sequence 1, launch sound 27
 *   type 2 -> tile 0x30b, sequence 10 (803..806 blast), launch sound 46
 *   type 3 -> tile 0x302, sequence 1, launch sound 64
 * The original actor-health table is not ported, so hits on actors with no
 * world sequence can only stop the projectile and play its impact sequence.
 */
static void fate_projectile_unlink(short slot)
{
    if (slot < 0 || slot >= f_projectile_count) return;
    f_projectile_list[slot] = f_projectile_list[f_projectile_count - 1];
    --f_projectile_count;
}

static short fate_spawn_player_projectile(int type, long x, long y, long z,
                                          short sect, long vx, long vy, long vz)
{
    short n;
    int tile, tag;

    if (type == 1) { tile = 0x31d; tag = 0x0100; }
    else if (type == 2) { tile = 0x30b; tag = 0x0a00; }
    else if (type == 3) { tile = 0x302; tag = 0x0100; }
    else return -1;

    if (sect < 0 || sect >= numsectors) return -1;
    if (f_projectile_count >= 511)
    {
        puts("FATE: projectile list overflow");
        return -1;
    }

    n = (short)insertsprite(sect, 0);
    if (n < 0) return -1;
    sprite[n].x = x;
    sprite[n].y = y;
    sprite[n].z = z;
    sprite[n].cstat = 128;
    sprite[n].picnum = (short)tile;
    sprite[n].shade = -64;
    sprite[n].pal = 0;
    sprite[n].clipdist = 0;
    sprite[n].xrepeat = 8;
    sprite[n].yrepeat = 8;
    sprite[n].xoffset = 0;
    sprite[n].yoffset = 0;
    sprite[n].ang = 0;
    sprite[n].owner = 1;
    sprite[n].xvel = (short)vx;
    sprite[n].yvel = (short)vy;
    sprite[n].zvel = (short)vz;
    sprite[n].lotag = (short)tag;
    sprite[n].hitag = 0;
    sprite[n].extra = 0;
    f_projectile_list[f_projectile_count++] = n;
    if (type == 1) fate_sound(27, 0, 0, 0);
    else if (type == 2) fate_sound(46, 0, 0, 0);
    else if (type == 3) fate_sound(64, 0, 0, 0);
    return n;
}

static void fate_projectile_impact(short projectile, short target)
{
    if (target >= 0 && target < MAXSPRITES &&
        sprite[target].statnum < MAXSTATUS &&
        !fate_apply_projectile_hit(target, projectile))   /* actors: projectile_hit.c */
    {
        /* A target's own high lotag byte selects its Fate sequence. */
        if ((sprite[target].lotag & 0xff00) != 0)
            fate_start_sequence(target);
        /* Switch sprites are hit by the low lotag 4 convention. */
        if ((sprite[target].lotag & 255) == 4)
            fate_dispatch_hit(sprite[target].hitag & 255);
    }

    /* The projectile's high lotag byte selects its impact effect. In
     * particular, family 2 becomes Fate sequence 10 (tiles 803..806). */
    if (projectile >= 0 && projectile < MAXSPRITES &&
        sprite[projectile].statnum < MAXSTATUS)
        fate_start_sequence(projectile);
}

static void fate_update_projectiles(void)
{
    short i = 0;
    while (i < f_projectile_count)
    {
        short n = f_projectile_list[i];
        spritetype *sp;
        long oldx, oldy, oldz, xvect, yvect, dz, ret;
        unsigned long code;
        short target = -1;

        if (n < 0 || n >= MAXSPRITES || sprite[n].statnum >= MAXSTATUS)
        {
            fate_projectile_unlink(i);
            continue;
        }
        sp = &sprite[n];
        oldx = sp->x;
        oldy = sp->y;
        oldz = sp->z;

        if (fate_actor_projectile_hits_player(n))
        {
            fate_projectile_unlink(i);
            fate_projectile_impact(n, -1);
            continue;
        }

        /* projectile_update.c advances x/y by velocity*ticks*4096 and z by
         * velocity*ticks/4, then calls Fate's move_sprite_.  fate_movesprite
         * is the port's equivalent: importantly it uses FATE_CLIP/CLIPMASK0.
         * The previous draft used CLIPMASK1, which ignores Fate's blocking
         * sprites (whose cstat uses bit 0), explaining missiles passing
         * through barrels and behaving unlike the DOS projectiles. */
        xvect = (long)sp->xvel * FATE_TPS * 4096L;
        yvect = (long)sp->yvel * FATE_TPS * 4096L;
        dz = ((long)sp->zvel * FATE_TPS) >> 2;
        ret = fate_movesprite(n, xvect, yvect, dz, 16, 16);

        if (ret != 0)
        {
            code = (unsigned long)ret & 0xffffUL;
            if (code >= 0xc000UL && code < 0xd000UL)
            {
                unsigned long hit = code - 0xc000UL;
                if (hit < MAXSPRITES) target = (short)hit;
            }

            /* projectile_update.c resolves every collision at the midpoint
             * between the last and current positions before starting impact. */
            sp = &sprite[n];
            sp->x = oldx + (sp->x - oldx) / 2;
            sp->y = oldy + (sp->y - oldy) / 2;
            sp->z = oldz + (sp->z - oldz) / 2;

            fate_projectile_unlink(i);
            fate_projectile_impact(n, target);
            continue;
        }
        ++i;
    }
}

#include "fate_actor.inc"
#include "fate_environment.inc"

/* sprite_view.c: select Fate's five stored directions plus X-mirrored views.
 * This is the directional-frame part of update_sprite_view(); Build handles
 * visibility sorting and the current renderer's normal interpolation. */
static int fate_is_directional_actor_tile(short tile)
{
    switch (tile)
    {
    case 2767: case 2762: case 2757: case 2752: case 2747: case 2742:
    case 2737: case 2732: case 2727: case 2707: case 2677: case 2672:
    case 2657: case 2652: case 2647: case 2642: case 2637: case 2632:
    case 2627: case 2622: case 2617: case 2597: case 2567: case 2562:
    case 2533: case 2528: case 2523: case 2518: case 2513: case 2493:
    case 2488: case 2441: case 2411: case 2406: case 2391: case 2386:
    case 2381: case 2376: case 2371: case 2366: case 2361: case 2356:
    case 2351: case 2331: case 2301: case 2296: case 843: case 838:
    case 833: case 785: case 766: case 165:
        return 1;
    default:
        return 0;
    }
}

static void fate_update_sprite_view(void)
{
    long i;
    f_directional_view_count = 0;
    f_directional_view_base = -1;
    f_directional_view_selected = -1;
    for (i = 0; i < spritesortcnt && i < MAXSPRITESONSCREEN; ++i)
    {
        spritetype *view = &tsprite[i];
        short base = view->picnum;
        int frames, angle, direction;
        if (base < 0 || base >= MAXTILES || !fate_is_directional_actor_tile(base))
            continue;
        ++f_directional_view_count;
        if (f_directional_view_base < 0) f_directional_view_base = base;
        frames = (int)(picanm[base] & 63) + 1;
        angle = getangle((long)((unsigned long)view->x - (unsigned long)f_x),
                         (long)((unsigned long)view->y - (unsigned long)f_y));
        direction = ((view->ang + 3200 - angle) & 2047) >> 8;
        direction &= 7;
        if (direction <= 4)
        {
            view->picnum = (short)(base + direction * frames);
            view->cstat &= ~4;
        }
        else
        {
            view->picnum = (short)(base + frames * (8 - direction));
            view->cstat |= 4;
        }
        if (f_directional_view_selected < 0)
            f_directional_view_selected = view->picnum;
    }
}

/* ------------------------------------------------------------------------ */
/* Crushers -- init_crush_bank.c, activate_crush_sector.c, update_level_    */
/* effects.c, check_crushed_player.c, check_crushed_sprites.c and            */
/* flatten_sprite.c.  This is the original 64-byte entry state expressed as  */
/* normal C fields; no DOS register-ABI dependencies are needed here.       */
/* ------------------------------------------------------------------------ */
#pragma pack(push, 1)
typedef struct FateCrusher
{
    short sector_index;
    long ceiling_z, floor_z, open_z, last_shade_z;
    unsigned char visibility;
    signed char shade, darkest_shade;
    long active, direction, shade_interval, speed, acceleration;
    long center_x, center_y, automatic, reopen, restart;
    unsigned char reserved[3];
} FateCrusher;
#pragma pack(pop)

typedef char FateCrusherSizeCheck[(sizeof(FateCrusher) == 64) ? 1 : -1];
static FateCrusher f_crushers[16];
static short f_crusher_count;
/* The original keeps tagged crusher banks per board.  Persist the complete
 * 64-byte runtime entries when leaving a board so active/restart/direction
 * state is restored together with the saved .MOD geometry. */
static unsigned char f_level_crusher_state_valid[26];
static short f_level_crusher_count[26];
static FateCrusher f_level_crushers[26][16];


static int fate_crusher_slot(short sector_index)
{
    int i;
    for (i = 0; i < f_crusher_count; ++i)
        if (f_crushers[i].sector_index == sector_index) return i;
    return -1;
}

static void fate_crusher_sound(const FateCrusher *crusher)
{
    long dx = (long)((unsigned long)crusher->center_x - (unsigned long)f_x);
    long dy = (long)((unsigned long)crusher->center_y - (unsigned long)f_y);
    if (dx < 0) dx = -dx;
    if (dy < 0) dy = -dy;
    if (dx + dy < 8674) fate_sound(4, crusher->center_x, crusher->center_y, 0);
}

static void fate_crusher_activate(int slot, int silent)
{
    FateCrusher *crusher;
    short sec;
    long closed_z, goal;
    int animation;
    if (slot < 0 || slot >= f_crusher_count) return;
    crusher = &f_crushers[slot];
    sec = crusher->sector_index;
    closed_z = crusher->floor_z - 1024;
    animation = fate_getanimgoal(&sector[sec].ceilingz);
    if (animation >= 0)
    {
        if (f_animgoal[animation] == closed_z)
            f_animgoal[animation] = crusher->open_z;
        else
            f_animgoal[animation] = closed_z;
        f_animvel[animation] = 0;
        crusher->active = 1;
        if (!silent) fate_crusher_sound(crusher);
        return;
    }

    goal = closed_z;
    if (goal == crusher->ceiling_z)
    {
        goal = crusher->open_z;
        crusher->direction = 1;
    }
    else
        crusher->direction = 2;
    animation = fate_setanim(&sector[sec].ceilingz, goal,
                             crusher->speed, crusher->acceleration);
    if (animation >= 0)
    {
        crusher->active = 1;
        if (!silent) fate_crusher_sound(crusher);
    }
}

/* trigger_tagged_crushers.c.  The original reaches the bank entry as
 * `bank + slot * 64`, i.e. 8 bytes before the real entry, so its "mode" and
 * "latch" fields are really the entry's `automatic` (offset 49) and `reopen`
 * (offset 53).  A manual crusher simply activates.  An automatic crusher
 * activates and sets reopen = 1 (keep cycling), but if reopen is already 1 the
 * hit only clears it and returns, so the crusher finishes its stroke and then
 * stays parked open.  Crushers tagged 105..109 start with reopen = 1, which is
 * why a shoot-switch hit stops them and the next hit starts them again. */
static void fate_crusher_toggle_sector(short sector_index)
{
    int slot = fate_crusher_slot(sector_index);
    FateCrusher *crusher;
    if (slot < 0) return;                 /* original: report_game_error() */
    crusher = &f_crushers[slot];
    if (crusher->automatic != 1)
    {
        fate_crusher_activate(slot, 0);
        return;
    }
    if (crusher->reopen == 1)
    {
        crusher->reopen = 0;
        return;
    }
    fate_crusher_activate(slot, 0);
    crusher->reopen = 1;
}

static void fate_crusher_on_sector_entry(short sector_index)
{
    int slot = fate_crusher_slot(sector_index);
    if (slot >= 0 && f_crushers[slot].automatic != 1)
        fate_crusher_activate(slot, 0);
}

static void fate_init_crushers(void)
{
    short sec, w;
    f_crusher_count = 0;
    for (sec = 0; sec < numsectors; ++sec)
    {
        FateCrusher *c;
        long n, sx, sy, shade, divisor;
        int tag = sector[sec].lotag;
        if (tag < 100 || tag > 114) continue;
        if (f_crusher_count >= 16) break;
        c = &f_crushers[f_crusher_count++];
        memset(c, 0, sizeof(*c));
        c->sector_index = sec;
        c->ceiling_z = sector[sec].ceilingz;
        c->open_z = sector[sec].ceilingz;
        c->last_shade_z = sector[sec].ceilingz;
        c->floor_z = sector[sec].floorz;
        c->visibility = sector[sec].visibility;
        shade = sector[sec].floorshade;
        if (shade > 32) shade = 32;
        if (shade < -32) shade = -32;
        sector[sec].floorshade = (signed char)shade;
        c->shade = c->darkest_shade = (signed char)shade;
        divisor = 32 - shade;
        if (divisor < 0) divisor = -divisor;
        if (divisor == 0) divisor = 1;
        c->shade_interval = (c->floor_z - c->ceiling_z) / divisor;
        if (c->shade_interval < 1) c->shade_interval = 1;
        switch (tag)
        {
        case 100: c->speed = c->acceleration = 1; break;
        case 101: c->speed = c->acceleration = 4; break;
        case 102: c->speed = c->acceleration = 12; break;
        case 103: c->speed = c->acceleration = 32; break;
        case 104: c->speed = c->acceleration = 128; break;
        case 105: c->speed = c->acceleration = 1; c->automatic = c->reopen = 1; break;
        case 106: c->speed = c->acceleration = 6; c->automatic = c->reopen = 1; break;
        case 107: c->speed = c->acceleration = 32; c->automatic = c->reopen = 1; break;
        case 108: c->speed = c->acceleration = 64; c->automatic = c->reopen = 1; break;
        case 109: c->speed = c->acceleration = 160; c->automatic = c->reopen = 1; break;
        case 110: c->speed = c->acceleration = 1; c->automatic = 1; break;
        case 111: c->speed = c->acceleration = 6; c->automatic = 1; break;
        case 112: c->speed = c->acceleration = 32; c->automatic = 1; break;
        case 113: c->speed = c->acceleration = 64; c->automatic = 1; break;
        case 114: c->speed = c->acceleration = 160; c->automatic = 1; break;
        }
        sx = sy = 0;
        n = sector[sec].wallnum;
        for (w = sector[sec].wallptr; w < sector[sec].wallptr + sector[sec].wallnum; ++w)
        { sx += wall[w].x; sy += wall[w].y; }
        if (n > 0) { sx /= n; sy /= n; }
        c->center_x = sx; c->center_y = sy;
    }
    /* Restore per-board crusher bank state after reconstructing the static
     * sector mapping.  Sector IDs are checked because maps may have different
     * crusher counts/order; saved .MOD files retain the associated geometry. */
    if (f_level >= 0 && f_level < 26 && f_level_crusher_state_valid[f_level])
    {
        int i, j, restored = 0;
        for (i = 0; i < f_crusher_count; ++i)
            for (j = 0; j < f_level_crusher_count[f_level]; ++j)
                if (f_crushers[i].sector_index == f_level_crushers[f_level][j].sector_index)
                {
                    f_crushers[i] = f_level_crushers[f_level][j];
                    ++restored;
                    break;
                }
        (void)restored;
    }
    else
    {
        /* Fate's board setup automatically starts tags 105..109 only. */
        int i;
        for (i = 0; i < f_crusher_count; ++i)
            if (f_crushers[i].automatic == 1 && f_crushers[i].reopen == 1)
                fate_crusher_activate(i, 1);
    }
    fate_environment_load_board();
}

static void fate_flatten_sprite(short slot)
{
    spritetype *sp = &sprite[slot];
    sectortype *where;
    long height, middle;
    if (sp->sectnum < 0 || sp->sectnum >= numsectors) return;
    where = &sector[sp->sectnum];
    height = (long)tilesizy[sp->picnum] * sp->yrepeat * 2;
    if (!(sp->cstat & 0x80))
    {
        if (sp->z != where->floorz)
        {
            middle = (where->floorz + where->ceilingz) >> 1;
            sp->z = middle;
            if (middle < where->floorz) sp->z = where->floorz;
        }
    }
    else if (sp->z >= where->floorz - 3072)
    {
        middle = (where->floorz + where->ceilingz) >> 1;
        sp->z = middle;
        if (middle < where->floorz) sp->z = where->floorz - height;
    }
}

static void fate_crush_sprite(short slot)
{
    spritetype *sp;
    int actor;
    if (slot < 0 || slot >= MAXSPRITES) return;
    sp = &sprite[slot];
    if (sp->statnum >= MAXSTATUS || sp->sectnum < 0 || sp->sectnum >= numsectors) return;
    actor = f_sprmap[slot];
    if (actor >= 0 && actor < FATE_ACTOR_SLOTS)
    {
        /* flatten_sprite.c crush_sprite(): no guard for an already-dead actor.
         * A corpse under the crusher re-runs this on every stroke, and
         * start_sequence() advances its lotag sequence stage each time. */
        FateActor *A = &f_act[actor];
        A->health = 0;
        sp->z = sector[sp->sectnum].floorz;
        fate_actor_adjust_corpse_width(sp);
        A->kind = 3;
        sp->cstat = 0;
        fate_start_sequence(slot);
    }
    else if ((sp->lotag & 0xff00) != 0)
        fate_start_sequence(slot);
    else
        fate_flatten_sprite(slot);
}

/* check_crushed_sprites.c: every sprite in the sector whose height
 * (tile height * yrepeat * 2) no longer fits between floor and the moving
 * ceiling is crushed (crush_sprite).  The player is not a world sprite here. */
static void fate_check_crushed_sprites(short sec)
{
    short spidx, next;
    for (spidx = headspritesect[sec]; spidx >= 0; spidx = next)
    {
        long height;
        next = nextspritesect[spidx];
        if (sprite[spidx].statnum >= MAXSTATUS) continue;
        if (sprite[spidx].picnum < 0 || sprite[spidx].picnum >= MAXTILES) continue;
        height = (long)tilesizy[sprite[spidx].picnum] * sprite[spidx].yrepeat;
        height *= 2;
        if (sector[sec].floorz - height < sector[sec].ceilingz)
            fate_crush_sprite(spidx);
    }
}

static void fate_update_crushers(void)
{
    int i;
    for (i = 0; i < f_crusher_count; ++i)
    {
        FateCrusher *c = &f_crushers[i];
        short sec = c->sector_index;
        long ceiling, delta;
        int direction;
        if (c->active != 1) continue;
        ceiling = sector[sec].ceilingz;
        c->ceiling_z = ceiling;
        if (ceiling > c->open_z && ceiling != c->floor_z - 1024)
        {
            delta = ceiling - c->last_shade_z;
            if (delta < 0) delta = -delta;
            if (delta >= c->shade_interval)
            {
                if (c->last_shade_z > ceiling)
                {
                    if (c->shade > c->darkest_shade) --c->shade;
                    if (c->shade < c->darkest_shade) c->shade = c->darkest_shade;
                }
                else
                {
                    if (c->shade < 32) ++c->shade;
                    if (c->shade > 32) c->shade = 32;
                }
                sector[sec].floorshade = c->shade;
                c->last_shade_z = ceiling;
            }
        }
        direction = (int)c->direction;
        if (direction == 2)
        {
            if (f_sect == sec && sector[sec].floorz - 0x4000 < sector[sec].ceilingz)
            {
                if (f_horiz > 100) f_horiz = 100;
                f_horiz -= (c->speed >> 1) + 8;
                if (f_horiz < 0) f_horiz = 0;
                fate_adjust_status_value((short)(-((unsigned long)c->speed << 4)));
            }
            fate_check_crushed_sprites(sec);
        }
        if (fate_getanimgoal(&sector[sec].ceilingz) < 0)
        {
            c->active = 0;
            if (direction == 2)
            {
                if (f_sect == sec && sector[sec].floorz - 0x4000 < sector[sec].ceilingz)
                {
                    if (f_horiz > 100) f_horiz = 100;
                    f_horiz -= (c->speed >> 1) + 8;
                    if (f_horiz < 0) f_horiz = 0;
                    fate_adjust_status_value((short)(-((unsigned long)c->speed << 4)));
                }
                fate_check_crushed_sprites(sec);     /* update_level_effects.c: second call, at completion */
                c->ceiling_z = c->floor_z - 1024;
            }
            c->direction = 0;
            fate_crusher_sound(c);
            if (c->automatic == 1 && c->reopen == 1)
                c->restart = 1;
            else if (c->automatic == 1 && c->reopen == 0 &&
                     c->floor_z - 1024 == c->ceiling_z)
                c->restart = 1;
        }
    }
    /* The original performs a second pass for queued automatic restarts. */
    for (i = 0; i < f_crusher_count; ++i)
        if (f_crushers[i].restart == 1)
        {
            fate_crusher_activate(i, 0);
            f_crushers[i].restart = 0;
        }
}

static void fate_save_level_system_state(int level)
{
    int i;
    if (level < 0 || level >= 26) return;
    f_level_door_count[level] = f_door_count;
    for (i = 1; i <= f_door_count && i <= FATE_MAXDOORS; ++i)
    {
        f_level_door_ids[level][i] = f_door_ids[i];
        f_level_door_active[level][i] = f_door_active[i];
        f_level_door_x[level][i] = f_door_x[i];
        f_level_door_y[level][i] = f_door_y[i];
    }
    f_level_door_state_valid[level] = 1;

    f_level_crusher_count[level] = f_crusher_count;
    if (f_crusher_count > 0)
        memcpy(f_level_crushers[level], f_crushers,
               (size_t)f_crusher_count * sizeof(FateCrusher));
    f_level_crusher_state_valid[level] = 1;
}

/* save_board_sprites.c's restore_addresses/restore_values are the original
 * animation pointer/goal pairs (confirmed by Fate-RE's build probe). The DOS
 * transition writes every active animated field to its goal before writing
 * the .MOD map. This commits open/closed door and crusher geometry instead
 * of saving a half-way frame and trying to replay stale animation pointers. */
static void fate_finish_animations_for_level_save(long saved_values[FATE_MAXANIM],
                                                  short *saved_count)
{
    int i;
    *saved_count = f_animcnt;
    for (i = 0; i < f_animcnt && i < FATE_MAXANIM; ++i)
    {
        saved_values[i] = *f_animptr[i];
        *f_animptr[i] = f_animgoal[i];
    }
}

static void fate_restore_animations_after_save_failure(
    const long saved_values[FATE_MAXANIM], short saved_count)
{
    int i;
    for (i = 0; i < saved_count && i < FATE_MAXANIM; ++i)
        if (f_animptr[i]) *f_animptr[i] = saved_values[i];
}

static void fate_update_sector_triggers(void)
{
    short old_sector = f_previous_sector;
    int changed;
    if (f_sect < 0 || f_sect >= numsectors) return;
    changed = (f_sect != old_sector);
    if (sector[f_sect].lotag == 1)
    {
        fate_dispatch_hit((short)(sector[f_sect].hitag & 255));
        sector[f_sect].lotag = 0;
        sector[f_sect].hitag = (short)(sector[f_sect].hitag & 0xff00);
    }
    if (sector[f_sect].lotag == 2 && changed)
        fate_dispatch_hit((short)(sector[f_sect].hitag & 255));
    if (changed && sector[f_sect].lotag >= 100 && sector[f_sect].lotag <= 114)
        fate_crusher_on_sector_entry(f_sect);
    f_previous_sector = f_sect;
}

static void fate_fire_weapon(int projectile_type)
{
    long x, y, z, vx, vy, vz, aim_x, aim_y;
    long hx = 0, hy = 0, hz = 0, dx, dy, distance;
    short hs = -1, hw = -1, hsp = -1, sect;
    short projectile;
    int immediate = 0;

    f_player_action = 2;     /* gunfire alerts actors out to 4000 units [ASSUMED] */

    if (projectile_type == 0)
    {
        fate_melee();
        return;
    }
    if (f_selected_weapon < 0 || f_selected_weapon >= 4) return;
    if (f_weapon_stock[f_selected_weapon] <= 0) return;
    if (projectile_type < 1 || projectile_type > 3) return;

    /* player_projectile.c: projectile type 3 starts slightly off-axis; the
     * other weapon families use the player's exact forward vector. */
    --f_weapon_stock[f_selected_weapon];
    vx = sintable[(f_ang + 512) & 2047] >> 5;
    vy = sintable[f_ang & 2047] >> 5;
    vz = (100 - f_horiz) * 64;
    aim_x = vx;
    aim_y = vy;
    if (f_selected_weapon == 3)
    {
        aim_x = sintable[(f_ang + 527) & 2047] >> 5;
        aim_y = sintable[(f_ang + 15) & 2047] >> 5;
    }

    hitscan(f_x, f_y, f_z + 2048, f_sect, vx, vy, vz,
            &hs, &hw, &hsp, &hx, &hy, &hz, CLIPMASK1);
    dx = hx - f_x;
    dy = hy - f_y;
    distance = ksqrt((long)((unsigned long)dx * (unsigned long)dx +
                            (unsigned long)dy * (unsigned long)dy));

    x = f_x;
    y = f_y;
    z = f_z + 2048;
    if (hsp >= 0 && hsp < MAXSPRITES && distance < 1024)
    {
        immediate = 1;
        x = hx;
        y = hy;
        z = hz;
    }
    else
    {
        if (distance >= 512)
        {
            x += aim_x;
            y += aim_y;
        }
        z += vz;
    }

    sect = f_sect;
    updatesector(x, y, &sect);
    if (sect < 0) return;

    /* SPAWN in player_projectile.c plays the family launch sound and creates
     * the visible missile sprite with its original tile/tag/velocity fields. */
    projectile = fate_spawn_player_projectile(projectile_type, x, y, z,
                                               sect, vx, vy, vz);
    if (projectile < 0) return;

    if (immediate)
    {
        /* The DOS code backs a distant immediate hit one velocity step away
         * from the contact point before applying the impact/sequence. */
        if (distance > 700)
        {
            sprite[projectile].x -= vx;
            sprite[projectile].y -= vy;
            sprite[projectile].z -= vz;
        }
        fate_projectile_unlink((short)(f_projectile_count - 1));
        fate_projectile_impact(projectile, hsp);
    }
}

static void fate_weapon_trigger(int action)
{
    const FateWeaponAnimation *w;
    short start, end, fire, type;

    if (f_wpn_state != 0 || f_selected_weapon < 0 || f_selected_weapon >= 4)
        return;
    w = &fate_weapon_animations[f_selected_weapon];

    if (action == 2)
    {
        if (!w->secondary_start) return;
        if (f_selected_weapon > 0 && f_weapon_alt_stock[f_selected_weapon] <= 0)
            return;
        start = w->secondary_start;
        end = w->secondary_end;
        fire = w->secondary_fire;
        type = w->secondary_projectile;
    }
    else
    {
        if (f_selected_weapon > 0 && f_weapon_stock[f_selected_weapon] <= 0)
            return;
        start = w->primary_start;
        end = w->primary_end;
        fire = w->primary_fire;
        type = w->primary_projectile;
    }

    f_wpn_displayed_weapon = f_selected_weapon;
    f_wpn_tile = start;
    f_wpn_end_tile = end;
    f_wpn_fire_tile = fire;
    f_wpn_projectile_type = type;
    f_wpn_frame_direction = (start <= end) ? 0 : -1;
    f_wpn_state = 4;
    f_wpn_tick = totalclock;
    if (f_wpn_tile == f_wpn_fire_tile)
        fate_fire_weapon(f_wpn_projectile_type);
}

/* spawn_counted_player_effect (0x109f9, disassembled from FATE.EXE): the
 * grenade throw.  Needs a grenade in effect_count; spawns sprite template 36
 * (tile 0x23e, an impact tile, so it explodes on first contact through the
 * blast code) at the player's x/y, z + 4000, steps it ~256 units out to the
 * side with movesprite, then launches it:
 *   xvel = speed * (sin(ang+512) >> 3)      yvel = speed * (sin(ang) >> 3)
 *   zvel = -1000
 * and adds the player's own velocity (<< 3) to all three before listing it. */
static void fate_throw_grenade(void)
{
    short n;
    if (f_effect_count <= 0) return;
    --f_effect_count;
    n = fate_spawn_template(36, f_x, f_y, f_z + 4000, f_sect);
    if (n < 0) return;
    fate_movesprite(n, (long)sintable[(f_ang + 212) & 2047] * 256,
                       (long)sintable[(f_ang - 300) & 2047] * 256, 0, 1024, 1024);
    sprite[n].xvel = (short)(f_effect_speed * (sintable[(f_ang + 512) & 2047] >> 3));
    sprite[n].yvel = (short)(f_effect_speed * (sintable[f_ang & 2047] >> 3));
    sprite[n].zvel = -1000;
    sprite[n].xvel = (short)(sprite[n].xvel + f_pxvel * 8);
    sprite[n].yvel = (short)(sprite[n].yvel + f_pyvel * 8);
    /* the player sprite's zvel is only ever zeroed, so nothing is added */
    fate_add_listed(n);
}

/* player_weapon_tail.c + collect_input.c.  `selection` (here
 * f_selected_inventory_slot) is both the key-selected slot and the requested
 * weapon (buttons = selection << 13); refresh_inventory() rewrites it, which
 * is the autoswitch, and pickups write it too.  Number keys are consumed even
 * when the slot is unavailable.  Primary: fists act once per press (the key is
 * consumed), guns repeat while held; slot 1 with empty primary stock uses its
 * alternate action; a weapon with BOTH stocks at zero triggers
 * refresh_inventory().  Secondary is one action per press.  The throw key
 * charges +16 per frame from 0x100 and throws on release at min(charge>>8, 4). */
static void fate_weapon_collect_input(void)
{
    int primary, secondary, slot, action = 0;

    if (KB_KeyPressed(sc_1)) { KB_ClearKeyDown(sc_1); f_selected_inventory_slot = 0; }
    if (KB_KeyPressed(sc_2))
    {
        KB_ClearKeyDown(sc_2);
        if (f_item_enabled[1] == 1) f_selected_inventory_slot = 1;
    }
    if (KB_KeyPressed(sc_3))
    {
        KB_ClearKeyDown(sc_3);
        if (f_item_enabled[2] == 1 &&
            (f_weapon_stock[2] > 0 || f_weapon_alt_stock[2] > 0))
            f_selected_inventory_slot = 2;
    }
    if (KB_KeyPressed(sc_4))
    {
        KB_ClearKeyDown(sc_4);
        if (f_item_enabled[3] == 1 && f_weapon_stock[3] > 0)
            f_selected_inventory_slot = 3;
    }
    f_wpn_requested_weapon = (short)(f_selected_inventory_slot & 7);

    slot = f_selected_weapon;
    primary = KB_KeyPressed(sc_LeftControl);
    secondary = KB_KeyPressed(sc_LeftAlt);

    if (!primary) f_primary_latched = 0;
    else if (slot != 0 || !f_primary_latched)
    {
        if (slot == 0) f_primary_latched = 1;          /* fists consume the key */
        if (slot == 1 && f_weapon_stock[1] <= 0) action = 2;
        if (slot < 1) action = 1;
        else
        {
            if (f_weapon_stock[slot] > 0) action = 1;
            if (f_weapon_stock[slot] == 0 && f_weapon_alt_stock[slot] == 0)
                fate_refresh_inventory();
        }
    }

    if (!secondary) f_secondary_latched = 0;
    else if (!f_secondary_latched)
    {
        f_secondary_latched = 1;                       /* key consumed on read */
        if (slot < 1) action = 2;
        else
        {
            if (f_weapon_alt_stock[slot] > 0) action = 2;
            if (f_weapon_stock[slot] == 0 && f_weapon_alt_stock[slot] == 0)
                fate_refresh_inventory();
        }
    }

    if (KB_KeyPressed(sc_G))
        f_weapon_charge = (unsigned short)(f_weapon_charge + 16);
    else if (f_weapon_charge > 0x100)
    {
        f_effect_speed = (short)(f_weapon_charge >> 8);
        if (f_effect_speed > 4) f_effect_speed = 4;
        f_weapon_charge = 0x100;
        action = 3;
    }

    if (action == 3) f_throw_request = 1;
    else if (action != 0 && f_wpn_state == 0) f_wpn_pending_action = (short)action;
}

static void fate_weapon_update(void)
{
    const FateWeaponAnimation *w;
    int advance = 0;
    short tile;

    if (totalclock - f_wpn_tick > 6)
    {
        f_wpn_tick = totalclock;
        advance = 1;
    }

    if (f_wpn_state == 0)
    {
        if (f_wpn_requested_weapon != f_selected_weapon)
        {
            w = &fate_weapon_animations[f_selected_weapon];
            f_wpn_transition_weapon = f_wpn_requested_weapon;
            f_wpn_displayed_weapon = f_selected_weapon;
            f_wpn_tile = w->lower_start;
            f_wpn_end_tile = w->lower_end;
            f_wpn_frame_direction = (f_wpn_tile <= f_wpn_end_tile) ? 0 : -1;
            f_wpn_state = 1;
            return;
        }
        if (f_wpn_pending_action)
        {
            tile = (short)f_wpn_pending_action;
            f_wpn_pending_action = 0;
            fate_weapon_trigger(tile);
        }
        return;
    }

    if (f_wpn_state == 1) /* LOWERING */
    {
        if (f_wpn_frame_direction == 0)
        {
            if (f_wpn_tile >= f_wpn_end_tile) f_wpn_state = 2;
            else if (advance) ++f_wpn_tile;
        }
        else
        {
            if (f_wpn_tile <= f_wpn_end_tile) f_wpn_state = 2;
            else if (advance) --f_wpn_tile;
        }
        return;
    }

    if (f_wpn_state == 2) /* START_RAISING */
    {
        w = &fate_weapon_animations[f_wpn_transition_weapon];
        f_wpn_state = 3;
        f_wpn_displayed_weapon = f_wpn_transition_weapon;
        f_wpn_tile = w->base_tile;
        f_wpn_end_tile = w->ready_tile;
        f_wpn_frame_direction = (f_wpn_tile <= f_wpn_end_tile) ? 0 : -1;
        return;
    }

    if (f_wpn_state == 3) /* RAISING */
    {
        if (f_wpn_frame_direction == 0)
        {
            if (f_wpn_tile >= f_wpn_end_tile)
            {
                f_selected_weapon = f_wpn_transition_weapon;
                f_wpn_state = 0;
            }
            else if (advance) ++f_wpn_tile;
        }
        else
        {
            if (f_wpn_tile <= f_wpn_end_tile)
            {
                f_selected_weapon = f_wpn_transition_weapon;
                f_wpn_state = 0;
            }
            else if (advance) --f_wpn_tile;
        }
        return;
    }

    if (f_wpn_state == 4 && advance) /* FIRING */
    {
        if (f_wpn_frame_direction == 0)
        {
            if (f_wpn_tile >= f_wpn_end_tile)
            {
                w = &fate_weapon_animations[f_selected_weapon];
                f_wpn_tile = w->ready_tile;
                f_wpn_displayed_weapon = f_selected_weapon;
                f_wpn_state = 0;
            }
            else
            {
                ++f_wpn_tile;
                if (f_wpn_tile == f_wpn_fire_tile)
                    fate_fire_weapon(f_wpn_projectile_type);
            }
        }
        else
        {
            if (f_wpn_tile <= f_wpn_end_tile)
            {
                w = &fate_weapon_animations[f_selected_weapon];
                f_wpn_tile = w->ready_tile;
                f_wpn_displayed_weapon = f_selected_weapon;
                f_wpn_state = 0;
            }
            else
            {
                --f_wpn_tile;
                if (f_wpn_tile == f_wpn_fire_tile)
                    fate_fire_weapon(f_wpn_projectile_type);
            }
        }
    }
}

/* Exact port of the original updater at FATE.EXE 0x37ee0.
 * The machine-code sequence is:
 *   angle += scale * limit;
 *   if angle >= 0x800: angle=0x800, scale=-1;
 *   if angle <= 0:     angle=0,     scale=1;
 *   if idle and 0x330 < angle < 0x4d0: angle=0x400, scale=0;
 *   if moving and scale==0:            angle=0x400, scale=1.
 * The draw routine sets idle/limit after this updater runs, exactly as the
 * original frame order does. No extra easing, amplitude, or phase speed is
 * introduced by the port. */
static void fate_update_weapon_bob(void)
{
    f_wpn_bob_angle += f_wpn_bob_scale * f_wpn_bob_limit;

    if (f_wpn_bob_angle >= 0x800)
    {
        f_wpn_bob_angle = 0x800;
        f_wpn_bob_scale = -1;
    }
    if (f_wpn_bob_angle <= 0)
    {
        f_wpn_bob_angle = 0;
        f_wpn_bob_scale = 1;
    }

    if (f_wpn_idle)
    {
        if (f_wpn_bob_angle > 0x330 && f_wpn_bob_angle < 0x4d0)
        {
            f_wpn_bob_angle = 0x400;
            f_wpn_bob_scale = 0;
        }
    }
    else if (f_wpn_bob_scale == 0)
    {
        f_wpn_bob_angle = 0x400;
        f_wpn_bob_scale = 1;
    }
}

/* Port of render_gameplay_weapon.c + draw_weapon_overlay.c. These flags are
 * updated during drawing, after fate_update_weapon_bob(), as in the original
 * frame. The actual screen offsets are derived from angle/scale at draw time. */
static void fate_draw_weapon(void)
{
    int slot = f_wpn_displayed_weapon;
    int frame;
    long bob_x, bob_y;
    int movement, running;

    if (slot < 0 || slot >= 4 || !f_wpn_tile) return;

    movement = (f_in_fwd != 0 || f_in_str != 0 || f_in_turn != 0);
    running = ((f_input_word & 0x100) != 0);
    f_wpn_bob_limit = running ? 144 : 64;
    f_wpn_idle = (unsigned char)!movement;

    if (slot == 0)
        frame = f_wpn_tile - 1053;
    else
        frame = f_wpn_tile - fate_weapon_animations[slot].base_tile;
    if (frame < 0 || frame >= 18) return;

    bob_x = f_wpn_bob_angle >> 8;
    bob_y = f_wpn_bob_scale * (sintable[f_wpn_bob_angle & 2047] >> 11);
    rotatesprite((long)(fate_weapon_offsets[slot][frame][0] - 16 + bob_x) * 65536L,
                 (long)(fate_weapon_offsets[slot][frame][1] + bob_y + 9) * 65536L,
                 65536, 0, f_wpn_tile, -64, 0, 0x12,
                 0, 0, xdim - 1, ydim - 1);
}

static void fate_render(const char *mapname)
{
    char buf[82];
    (void)mapname;
    drawrooms(f_x, f_y, f_z, f_ang, f_horiz, f_sect);
    fate_update_sprite_view();
    drawmasks();
    fate_draw_status_panel();
    if (f_inventory_open)
        fate_draw_inventory_panel();
    else
    {
        fate_weapon_update();
        fate_draw_weapon();
    }
    if (totalclock < f_msg_until && f_msg[0])
        printext256((xdim - (long)strlen(f_msg) * 8) >> 1, ydim - 24, 31, -1, f_msg, 0);
    if (f_overlay)
    {
        sprintf(buf, "LV %d  objs %d  seq %d  hook %d  rot %d %d>%d",
                f_level, (int)f_movecount, (int)f_seqcount, (int)f_hook_done,
                (int)f_directional_view_count, (int)f_directional_view_base,
                (int)f_directional_view_selected);
        printext256(2, 16, 31, -1, buf, 0);
        sprintf(buf, "TERM state %d slot %d %d>%d",
                (int)f_terminal_diag_state, (int)f_terminal_diag_slot,
                (int)f_terminal_diag_from, (int)f_terminal_diag_level);
        printext256(2, 26, 31, -1, buf, 0);
        sprintf(buf, "P %ld,%ld PAD %ld,%ld",
                f_x, f_y, f_terminal_diag_x, f_terminal_diag_y);
        printext256(2, 36, 31, -1, buf, 0);
        sprintf(buf, "TO L%d %ld,%ld", (int)f_terminal_diag_level,
                f_terminal_diag_dest_x, f_terminal_diag_dest_y);
        printext256(2, 46, 31, -1, buf, 0);
    }
    nextpage();
}

/* Fate-RE presentation_tables.asm: fifteen intro cards and their original
 * duration units. dispatch_ticks() defines one unit as 120 timer ticks. */
static const short fate_intro_tiles[15] =
    { 200,201,202,203,204,205,206,207,208,209,210,211,212,213,214 };
static const short fate_intro_durations[15] =
    { 14,10,8,7,7,8,5,2,2,6,4,6,6,8,4 };

static int fate_wait_for_key_or_timeout(long deadline)
{
    while (totalclock < deadline)
    {
        _handle_events();
        sampletimer();
        if (KB_KeyPressed(sc_Escape))
        {
            KB_ClearKeyDown(sc_Escape);
            return 2; /* Escape aborts the remaining sequence. */
        }
        /* Original presentation_input() consumes one key and returns it;
         * dispatch_poll() advances to the next card for every key except 1.
         * Map the common gameplay/presentation keys to that one-frame step. */
        if (KB_KeyPressed(sc_Return)) { KB_ClearKeyDown(sc_Return); return 1; }
        if (KB_KeyPressed(sc_Space)) { KB_ClearKeyDown(sc_Space); return 1; }
        if (KB_KeyPressed(sc_UpArrow)) { KB_ClearKeyDown(sc_UpArrow); return 1; }
        if (KB_KeyPressed(sc_DownArrow)) { KB_ClearKeyDown(sc_DownArrow); return 1; }
        if (KB_KeyPressed(sc_LeftArrow)) { KB_ClearKeyDown(sc_LeftArrow); return 1; }
        if (KB_KeyPressed(sc_RightArrow)) { KB_ClearKeyDown(sc_RightArrow); return 1; }
        _idle();
    }
    return 0; /* natural timeout */
}

static void fate_show_intro(void)
{
    int i;
    long deadline;
    for (i = 0; i < 15; i++)
    {
        clearview(0);
        /* Build rotatesprite uses the 320x200 logical presentation space.
         * xdim/2 and ydim/2 are physical dimensions and shift the image
         * off-center (and off-screen) at resolutions above 320x200. */
        rotatesprite(160L << 16, 100L << 16,
                     65536, 0, fate_intro_tiles[i], 0, 0, 2,
                     0, 0, xdim - 1, ydim - 1);
        nextpage();
        deadline = totalclock + (long)fate_intro_durations[i] * 120;
        if (fate_wait_for_key_or_timeout(deadline) == 2) break;
    }
}

/* Main-menu entries and enabled/disabled flags from main_menu_records.asm.
 * The original keeps two record sets: one before a game is running and one
 * in-game (frame_state_772b8 != 0).  In-game NEW GAME/LOAD/SAVE/VIEW INTRO
 * are greyed and BACK TO GAME is enabled; selections 5/6 resume and 7 asks
 * for confirmation (dispatch_main_menu.asm, "YES INDEED"/"NO ACTUALLY").
 * Text is drawn with Fate's recovered ART glyph mapping.  Submenus (options,
 * help) are not ported yet and are ignored rather than faked. */
/* draw_menu_frame.asm / draw_menu_entries.asm: three layers, all top-left
 * anchored and covering the whole 320x200 screen, so nothing of the 3D view
 * shows through: title art 0x81f at y=0, panel 0x820 at y=75, and a 24-line
 * overlay strip at y=75 (0x822 for the main menu, 0x832 for the quit
 * confirmation).  The captions "MAIN MENU" / confirm title are passed to the
 * original but their placement is not recovered, so they are not drawn. */
static void fate_menu_backdrop(int overlay)
{
    rotatesprite(0, 0, 65536, 0, 0x81f, 0, 0, 0x12, 0, 0, xdim - 1, ydim - 1);
    rotatesprite(0, 75L << 16, 65536, 0, 0x820, 0, 0, 0x12, 0, 0, xdim - 1, ydim - 1);
    rotatesprite(0, 75L << 16, 65536, 0, (short)overlay, 0, 0, 0x12, 0, 0, xdim - 1, ydim - 1);
}

/* Entries are laid out from y=100 in 16-line steps; disabled records are
 * skipped entirely (draw_menu_entries.asm tests the enabled byte) and the
 * selected entry is shade -1 against 8 for the others. */
static void fate_menu_draw_list(const char **items, const unsigned char *enabled,
                                int count, int selected)
{
    int i, y = 100;
    for (i = 0; i < count; ++i)
    {
        if (!enabled[i]) continue;
        fate_draw_menu_centered(y, items[i], (signed char)(i == selected ? -1 : 8));
        y += FATE_MENU_SPACING;
    }
}

/* confirm_menu_action.asm: returns 1 for YES INDEED.  The original starts on
 * the first entry; this port starts on NO ACTUALLY so a stray Enter cannot
 * quit by accident. */
static int fate_confirm_quit(void)
{
    static const char *items[2] = { "YES INDEED", "NO ACTUALLY" };
    static const unsigned char enabled[2] = { 1, 1 };
    int selected = 1;
    for (;;)
    {
        fate_menu_backdrop(0x832);
        fate_menu_draw_list(items, enabled, 2, selected);
        nextpage();
        _handle_events();
        sampletimer();
        if (KB_KeyPressed(sc_UpArrow) || KB_KeyPressed(sc_DownArrow))
        {
            KB_ClearKeyDown(sc_UpArrow); KB_ClearKeyDown(sc_DownArrow);
            selected ^= 1;
        }
        else if (KB_KeyPressed(sc_Escape))
        {
            KB_ClearKeyDown(sc_Escape);
            return 0;
        }
        else if (KB_KeyPressed(sc_Return) || KB_KeyPressed(sc_Space))
        {
            KB_ClearKeyDown(sc_Return); KB_ClearKeyDown(sc_Space);
            return selected == 0;
        }
        _idle();
    }
}

/* main_menu_records.asm / dispatch_main_menu.asm: two record sets (before a
 * game, and in-game when frame_state_772b8 != 0).  Selections 5/6 resume and
 * 7 asks for confirmation.  OPTIONS / HELP submenus are not ported yet.
 * Returns 0 = quit, 1 = new game (front menu only), 2 = resume (in-game). */
static int fate_menu(int ingame)
{
    static const char *items[8] = {
        "NEW GAME", "OPTIONS", "LOAD GAME", "SAVE GAME",
        "HELP", "VIEW INTRO", "BACK TO GAME", "QUIT"
    };
    static const unsigned char enabled_front[8]  = { 1, 1, 0, 0, 1, 0, 0, 1 };
    static const unsigned char enabled_ingame[8] = { 0, 1, 0, 0, 1, 0, 1, 1 };
    const unsigned char *enabled = ingame ? enabled_ingame : enabled_front;
    int selected = ingame ? 6 : 0;
    for (;;)
    {
        fate_menu_backdrop(0x822);
        fate_menu_draw_list(items, enabled, 8, selected);
        nextpage();
        _handle_events();
        sampletimer();
        if (KB_KeyPressed(sc_UpArrow))
        {
            KB_ClearKeyDown(sc_UpArrow);
            do { selected = (selected + 7) & 7; } while (!enabled[selected]);
        }
        else if (KB_KeyPressed(sc_DownArrow))
        {
            KB_ClearKeyDown(sc_DownArrow);
            do { selected = (selected + 1) & 7; } while (!enabled[selected]);
        }
        else if (KB_KeyPressed(sc_Escape))
        {
            KB_ClearKeyDown(sc_Escape);
            return ingame ? 2 : 0;          /* ESC again resumes the game */
        }
        else if (KB_KeyPressed(sc_Return) || KB_KeyPressed(sc_Space))
        {
            KB_ClearKeyDown(sc_Return);
            KB_ClearKeyDown(sc_Space);
            if (selected == 0) return 1;
            if (selected == 6) return 2;
            if (selected == 7)
            {
                if (fate_confirm_quit()) return 0;
                continue;
            }
            /* OPTIONS / HELP: not ported; do not fake a submenu. */
        }
        _idle();
    }
}

/* run_difficulty_menu.c / difficulty_audio_control_menus.asm.
 * Selection indices and damage divisors match Fate-RE: EASY=4, MEDIUM=2,
 * HARD=1, PREVIOUS MENU=return to the main menu. */
static int fate_difficulty_menu(void)
{
    static const char *items[4] = { "EASY", "MEDIUM", "HARD", "PREVIOUS MENU" };
    static const unsigned char enabled[4] = { 1, 1, 1, 1 };
    int selected = (f_difficulty_divisor == 4) ? 0 :
                   (f_difficulty_divisor == 1) ? 2 : 1;
    for (;;)
    {
        fate_menu_backdrop(0x820);
        fate_draw_menu_centered(68, "DIFFICULTY", -1);
        fate_menu_draw_list(items, enabled, 4, selected);
        nextpage();
        _handle_events();
        sampletimer();
        if (KB_KeyPressed(sc_UpArrow))
        {
            KB_ClearKeyDown(sc_UpArrow);
            selected = (selected + 3) & 3;
        }
        else if (KB_KeyPressed(sc_DownArrow))
        {
            KB_ClearKeyDown(sc_DownArrow);
            selected = (selected + 1) & 3;
        }
        else if (KB_KeyPressed(sc_Escape))
        {
            KB_ClearKeyDown(sc_Escape);
            return 0;
        }
        else if (KB_KeyPressed(sc_Return) || KB_KeyPressed(sc_Space))
        {
            KB_ClearKeyDown(sc_Return);
            KB_ClearKeyDown(sc_Space);
            if (selected == 0) { f_difficulty_divisor = 4; return 1; }
            if (selected == 1) { f_difficulty_divisor = 2; return 1; }
            if (selected == 2) { f_difficulty_divisor = 1; return 1; }
            return 0;
        }
        _idle();
    }
}

/* ------------------------------------------------------------------------ */
/*  Pickups -- Fate-RE sprite_interaction.c. Direct status, weapon/ammo and  */
/*  record-backed 6x6 inventory collection are ported. Basic mouse/keyboard */
/*  storage, pickup, drop and swap are implemented; item recipes,           */
/*  consumption and world-targeted use remain incomplete.                   */
/* ------------------------------------------------------------------------ */
static void fate_collect_pickups_in_sector(short sect)
{
    short i, next;
    if (sect < 0 || sect >= numsectors) return;

    for (i = headspritesect[sect]; i >= 0; i = next)
    {
        long dx, dy, dz;
        short tile, tag;
        int consumed = 1, sound = -1, text_item = -1;

        next = nextspritesect[i];
        if (sprite[i].cstat & 0x8000) continue;
        dx = fate_abs_long_value(fate_wrap_sub(f_x, sprite[i].x));
        dy = fate_abs_long_value(fate_wrap_sub(f_y, sprite[i].y));
        if ((unsigned long)dx + (unsigned long)dy >= 512UL) continue;
        tile = sprite[i].picnum;
        if (tile < 0 || tile >= MAXTILES) continue;
        dz = (sprite[i].z >> 8) - (tilesizy[tile] >> 1);
        dz = fate_abs_long_value((f_z >> 8) - dz);
        if (dz > 55) continue;

        /* The low tag is recorded even for an unhandled tile or full grid. */
        tag = sprite[i].hitag & 255;
        if (tag >= 1 && tag <= 15) f_interaction_state[tag] = 1;

        switch (tile)
        {
            /* Record-backed inventory items. Messages and sounds occur before
             * the grid scan in the DOS routine; full inventory leaves sprite. */
            case 647: case 655: case 663:
                sound = 8; text_item = 20;
                goto fate_store_inventory_item;
            case 610:
                sound = 10; text_item = 5;
                goto fate_store_inventory_item;
            case 442: case 458: case 474:
                sound = 6; text_item = 21;
                goto fate_store_inventory_item;
            case 548:
                sound = 10; text_item = 11;
                goto fate_store_inventory_item;
            case 268:
            case 387: case 388:
            case 394: case 395: case 396: case 397: case 398: case 399:
            case 401: case 402:
            case 440: case 490: case 511: case 527:
            case 595: case 601: case 602: case 604: case 646:
fate_store_inventory_item:
                if (sound >= 0) fate_sound(sound, 0, 0, 0);
                if (text_item >= 0) fate_select_item(text_item);
                if (!fate_inventory_store_item(tile)) consumed = 0;
                break;

            case 590:
                f_status_flag = 1; sound = 8; text_item = 7; break;
            case 507: case 672:
                f_icon_left |= 1; sound = 6; text_item = 12; break;
            case 508: case 673:
                f_icon_mid |= 1; sound = 6; text_item = 13; break;
            case 509: case 674:
                f_icon_right |= 1; sound = 6; text_item = 14; break;
            case 603:
                if (f_health_tenths >= 1000) { consumed = 0; break; }
                fate_heal_player(250);
                sound = 9; text_item = 6; break;
            case 608:
                if (f_health_tenths >= 1000) { consumed = 0; break; }
                fate_heal_player(250);
                sound = 9; text_item = 10; break;
            case 638:
                if (f_health_tenths >= 1000) { consumed = 0; break; }
                fate_heal_player(150);
                sound = 9; text_item = 9; break;
            case 578:
                f_armor_tenths += 500; sound = 6; text_item = 4; break;
            case 577:
                f_effect_count += 20; sound = 8; text_item = 1; break;
            case 588:
                f_effect_count++; sound = 8; text_item = 1; break;
            case 589:
                f_effect_count += 5; sound = 8; text_item = 1; break;

            /* Ammo pickups select an already-unlocked weapon only when its
             * current stock is empty and its slot is ahead of the selection. */
            case 1209:
                sound = 8; text_item = 0;
                if (!f_weapon_stock[1] && f_selected_inventory_slot < 1 && f_item_enabled[1] == 1)
                    f_selected_inventory_slot = 1;
                f_weapon_stock[1] += 30; break;
            case 586:
                sound = 8; text_item = 0;
                if (!f_weapon_stock[2] && f_selected_inventory_slot < 2 && f_item_enabled[2] == 1)
                    f_selected_inventory_slot = 2;
                f_weapon_stock[2] += 15; break;
            case 587:
                sound = 8; text_item = 0;
                if (!f_weapon_stock[2] && f_selected_inventory_slot < 2 && f_item_enabled[2] == 1)
                    f_selected_inventory_slot = 2;
                f_weapon_stock[2] += 50; break;
            case 641:
                sound = 8; text_item = 0;
                if (!f_weapon_stock[3] && f_selected_inventory_slot < 3 && f_item_enabled[3] == 1)
                    f_selected_inventory_slot = 3;
                f_weapon_stock[3] += 50; break;
            case 642:
                sound = 8; text_item = 0;
                if (!f_weapon_stock[3] && f_selected_inventory_slot < 3 && f_item_enabled[3] == 1)
                    f_selected_inventory_slot = 3;
                f_weapon_stock[3] += 150; break;

            case 564:
                if (!f_item_enabled[1] && f_selected_inventory_slot < 1) f_selected_inventory_slot = 1;
                f_weapon_stock[1] += 5; f_item_enabled[1] = 1;
                sound = 8; text_item = 8; break;
            case 556: case 611:
                if (!f_item_enabled[2] && f_selected_inventory_slot < 2) f_selected_inventory_slot = 2;
                f_weapon_stock[2] += 25; f_item_enabled[2] = 1;
                sound = 8; text_item = 2; break;
            case 613:
                if (!f_item_enabled[3] && f_selected_inventory_slot < 3) f_selected_inventory_slot = 3;
                f_weapon_stock[3] += 50; f_item_enabled[3] = 1;
                sound = 8; text_item = 3; break;

            default:
                consumed = 0;
                break;
        }

        if (!consumed) continue;
        if (sound >= 0 && tile != 647 && tile != 655 && tile != 663 && tile != 610 &&
            tile != 442 && tile != 458 && tile != 474 && tile != 548)
            fate_sound(sound, 0, 0, 0);
        if (text_item >= 0 && tile != 647 && tile != 655 && tile != 663 && tile != 610 &&
            tile != 442 && tile != 458 && tile != 474 && tile != 548)
            fate_select_item(text_item);
        fate_remove_sprite(i);
    }
}

static void fate_collect_pickups(void)
{
    short w, n;
    if (f_sect < 0 || f_sect >= numsectors) return;
    fate_collect_pickups_in_sector(f_sect);
    for (w = sector[f_sect].wallptr;
         w < sector[f_sect].wallptr + sector[f_sect].wallnum; ++w)
    {
        n = wall[w].nextsector;
        if (n >= 0 && n < numsectors && n != f_sect)
            fate_collect_pickups_in_sector(n);
    }
}

/* check_teleport_terminals.c: a terminal activates when both horizontal
 * coordinate deltas are below 256. Fate first removes active projectiles,
 * then waits until moving sprites and active sequences have settled. */
static int fate_check_teleport_terminals(void)
{
    int slot;
    const FateTeleportTerminal *terminal;
    short projectile;
    long dx, dy;
    long spawn_x, spawn_y, spawn_z;
    short spawn_angle, spawn_sector, saved_anim_count;
    long saved_anim_values[FATE_MAXANIM];
    char mapfile[128], savefile[128];
    int old_level, new_level, sprite_index;

    if (f_level < 0 || f_level >= 26) return 0;
    for (slot = 0; slot < 5; ++slot)
    {
        terminal = &fate_teleport_terminals[f_level][slot];
        if (terminal->x == -1) return 0;

        dx = fate_abs_long_value((long)((unsigned long)terminal->x - (unsigned long)f_x));
        dy = fate_abs_long_value((long)((unsigned long)terminal->y - (unsigned long)f_y));
        if (dx >= 256 || dy >= 256) continue;
        f_terminal_diag_state = 1;
        f_terminal_diag_slot = (short)slot;
        f_terminal_diag_from = (short)f_level;
        f_terminal_diag_level = (short)terminal->level;
        f_terminal_diag_x = terminal->x;
        f_terminal_diag_y = terminal->y;
        f_terminal_diag_dest_x = terminal->destination_x;
        f_terminal_diag_dest_y = terminal->destination_y;

        /* The original removes every outstanding projectile before testing
         * moving/sequence blockers. Keep the two lists distinct in this port. */
        while (f_projectile_count > 0)
        {
            projectile = f_projectile_list[f_projectile_count - 1];
            if (projectile >= 0 && projectile < MAXSPRITES &&
                sprite[projectile].statnum < MAXSTATUS)
                fate_remove_sprite(projectile);
            --f_projectile_count;
        }

        /* Fate-RE also checks float_sprite_count. NeuFate has no separate
         * float-sprite list yet, so the port can currently test moving and
         * active-sequence lists only. */
        /* Match Fate-RE's transition gate: moving sprites and active
         * sequences block travel. Active sector/wall animations are committed
         * to their goals immediately before the .MOD snapshot, as the DOS
         * save_board_sprites routine does. */
        if (f_movecount + f_seqcount != 0)
        {
            sprintf(f_msg, "TERMINAL WAITING: MOVING %d / SEQUENCES %d",
                    (int)f_movecount, (int)f_seqcount);
            f_msg_until = totalclock + 15;
            continue;
        }

        new_level = terminal->level;
        if (new_level == f_level)
        {
            /* Fate level 5, terminal 1 invokes apply_terminal_special_case(),
             * whose body is not recovered as C yet. Do not invent its effect. */
            if (f_level == 5 && slot == 1 && !f_terminal_special_message_shown)
            {
                f_terminal_diag_state = 5;
                strncpy(f_msg, "SPECIAL TERMINAL EFFECT NOT PORTED", sizeof(f_msg)-1);
                f_msg[sizeof(f_msg)-1] = 0;
                f_msg_until = totalclock + 360;
                f_terminal_special_message_shown = 1;
            }
            continue;
        }
        if (new_level < 0 || new_level >= 26) continue;

        old_level = f_level;
        spawn_x = spawn_y = spawn_z = 0;
        spawn_angle = spawn_sector = 0;
        if (!fate_level_map_filename(new_level, f_level_modified[new_level] != 0,
                                     1, mapfile, sizeof(mapfile)))
        {
            /* A previously visited board must resolve to its .MOD snapshot;
             * silently falling back to the original .MAP would resurrect
             * doors, pickups and enemies. */
            f_terminal_diag_state = 2;
            if (f_level_modified[new_level])
                strncpy(f_msg, "SAVED LEVEL FILE IS MISSING", sizeof(f_msg)-1);
            else
                strncpy(f_msg, "DESTINATION LEVEL IS NOT INCLUDED", sizeof(f_msg)-1);
            f_msg[sizeof(f_msg)-1] = 0;
            f_msg_until = totalclock + 360;
            return 0;
        }
        /* Preflight completed before modifying the current board. */

        /* Match save_level_and_load_board(): actor sprites are held in the
         * per-level actor state, while the Build map writer serializes all
         * remaining world sprites plus sector and wall geometry. */
        f_level_icons[old_level][0] = (unsigned char)(f_icon_left != 0);
        f_level_icons[old_level][1] = (unsigned char)(f_icon_mid != 0);
        f_level_icons[old_level][2] = (unsigned char)(f_icon_right != 0);
        fate_save_level_system_state(old_level);
        fate_finish_animations_for_level_save(saved_anim_values, &saved_anim_count);
        fate_actor_save_board(old_level);
        if (!fate_level_map_filename(old_level, 1, 0, savefile, sizeof(savefile)) ||
            saveboard(savefile, &f_x, &f_y, &f_z, &f_ang, &f_sect) < 0)
        {
            /* Keep the current board playable if the snapshot cannot be
             * written: restore in-flight geometry and the actor sprites. */
            fate_restore_animations_after_save_failure(saved_anim_values, saved_anim_count);
            fate_actor_load_board(old_level);
            f_terminal_diag_state = 3;
            strncpy(f_msg, "COULD NOT SAVE CURRENT LEVEL", sizeof(f_msg)-1);
            f_msg[sizeof(f_msg)-1] = 0;
            f_msg_until = totalclock + 360;
            return 0;
        }
        f_level_modified[old_level] = 1;
        /* The just-written MOD has completed animation geometry. Its live
         * animation table must not retain pointers into the outgoing board. */
        f_animcnt = 0;

        /* initialize_destination clears stale sprite tags before loading. */
        for (sprite_index = 0; sprite_index < MAXSPRITES; ++sprite_index)
        {
            sprite[sprite_index].lotag = 0;
            sprite[sprite_index].hitag = 0;
            sprite[sprite_index].extra = 0;
        }
        if (loadboard(mapfile, &spawn_x, &spawn_y, &spawn_z,
                      &spawn_angle, &spawn_sector) < 0)
        {
            /* The destination disappeared between preflight and load.  Reload
             * the board we just saved, then rehydrate its actors. */
            if (fate_level_map_filename(old_level, 1, 1, savefile, sizeof(savefile)) &&
                loadboard(savefile, &f_x, &f_y, &f_z, &f_ang, &f_sect) >= 0)
            {
                randomseed = 17L;
                fate_init_board_sprites(1);
                fate_register_doors();
                fate_actor_load_board(old_level);
                fate_init_crushers();
                updatesector(f_x, f_y, &f_sect);
            }
            f_terminal_diag_state = 3;
            strncpy(f_msg, "COULD NOT LOAD DESTINATION LEVEL", sizeof(f_msg)-1);
            f_msg[sizeof(f_msg)-1] = 0;
            f_msg_until = totalclock + 360;
            return 0;
        }

        /* initialize_destination(-1, destination_x, destination_y, entry,
         * modified) loads the board, then replaces its origin when both X/Y
         * are non-zero. Preserve the board's default spawn as a safety fallback. */
        if (terminal->destination_x != 0 && terminal->destination_y != 0)
        {
            f_x = terminal->destination_x;
            f_y = terminal->destination_y;
            f_ang = terminal->entry & 2047;
            f_sect = -1;
            updatesector(f_x, f_y, &f_sect);
            if (f_sect < 0)
            {
                f_x = spawn_x; f_y = spawn_y; f_ang = spawn_angle; f_sect = spawn_sector;
            }
        }
        else
        {
            f_x = spawn_x; f_y = spawn_y; f_ang = spawn_angle; f_sect = spawn_sector;
        }
        if (f_sect < 0 || f_sect >= numsectors)
        {
            /* loadboard supplied a valid spawn on success; this is defensive. */
            f_sect = spawn_sector;
            f_x = spawn_x; f_y = spawn_y; f_ang = spawn_angle;
        }
        if (f_sect < 0 || f_sect >= numsectors)
        {
            f_msg[0] = 0;
            return 0;
        }
        f_z = sector[f_sect].floorz - 8192;
        f_vz = 0;
        f_vertical_timer = 0;
        f_vertical_until = 0;
        f_defer_mode_change = f_force_attack_frame = 0;
        f_entry_hit_x = f_entry_hit_y = 0;

        /* Keep health, armor, weapon stocks and unlocked weapons across the
         * transition, as Fate-RE's gameplay_update.c does. */
        f_icon_left = f_level_icons[new_level][0];
        f_icon_mid = f_level_icons[new_level][1];
        f_icon_right = f_level_icons[new_level][2];
        f_level = new_level;
        f_terminal_diag_state = 4;
        f_terminal_diag_level = f_level;
        sprintf(f_msg, "ENTERED %s", fate_levels[f_level]);
        f_msg_until = totalclock + 180;

        /* Rebuild all board-owned lists and registrations; inventory/status
         * state is intentionally not reset. */
        f_movecount = 0;
        f_seqcount = 0;
        f_eventcount = 0;
        f_projectile_count = 0;
        randomseed = 17L;
        fate_init_board_sprites(f_level_modified[f_level] != 0);
        fate_register_doors();
        fate_actor_load_board(f_level);
        fate_init_crushers();
        f_previous_sector = f_sect;
        f_hook_guard = f_hook_done = 0;
        f_hook_prev = 0;

        /* Drop stale movement and attack input at a map boundary. */
        f_kb_fwd = f_kb_str = f_kb_turn = 0;
        f_in_fwd = f_in_str = f_in_turn = 0;
        f_turn_idx = 0;
        memset(f_turn_ring, 0, sizeof(f_turn_ring));
        f_mouse_dx = 0;
        f_use_held = 0;
        f_use_hold_wall = -1;
        f_use_heal_timer = 0;
        f_wpn_state = 0;
        f_wpn_pending_action = 0;
        f_primary_latched = f_secondary_latched = 0;
        f_wpn_requested_weapon = f_selected_weapon;
        f_selected_inventory_slot = f_selected_weapon;
        f_weapon_charge = 0x100;
        f_wpn_tick = totalclock;
        f_wpn_displayed_weapon = f_selected_weapon;
        if (f_selected_weapon > 0 && f_selected_weapon < 4)
            f_wpn_tile = fate_weapon_animations[f_selected_weapon].ready_tile;
        else
            f_wpn_tile = 0;
        /* A new board starts with the original centered/idle weapon bob state. */
        f_wpn_bob_angle = 0x400;
        f_wpn_bob_scale = 1;
        f_wpn_bob_limit = 64;
        f_wpn_idle = 1;
        f_level_changed = 1;
        return 1;
    }
    return 0;
}

static void fate_tick(void)
{
    /* FATE.EXE's gameplay HUD toggles cursor_mode with scan code 0x1c
     * (Enter). The panel is modal for the single-player port. */
    if (KB_KeyPressed(sc_Return))
    {
        KB_ClearKeyDown(sc_Return);
        f_inventory_open = (short)!f_inventory_open;
        f_inventory_mouse_latched = 0;
        f_inventory_mouse_frac_x = f_inventory_mouse_frac_y = 0;
        f_mouse_dx = 0;
    }
    if (f_inventory_open)
    {
        fate_inventory_keyboard_update();
        return;
    }
    if (f_player_dead) return;
    fate_advance_clock_update();
    fate_update_inventory_override();
    fate_collect_input();
    fate_player_motion();
    fate_update_sector_triggers();
    if (fate_check_teleport_terminals()) return;
    fate_collect_pickups();
    fate_weapon_collect_input();
    if (f_throw_request)             /* game_loop.c: weapon_action == 3 -> grenade */
    {
        f_throw_request = 0;
        fate_throw_grenade();
    }
    fate_update_weapon_bob();
    fate_update_proximity_sprites();
    fate_move_sprites();
    fate_update_projectiles();
    fate_actor_update();
    if (KB_KeyPressed(sc_Space))     /* default key_action_10: OPEN/CLOSE */
    {
        if (!f_use_held) { f_use_held = 1; fate_use(); }
        if (f_use_hold_wall >= 0) fate_update_use_hold();
    }
    else
    {
        f_use_held = 0;
        fate_release_use_hold();
    }
    fate_update_doors();
    fate_doanimations();
    fate_update_crushers();
    fate_update_panning();
    fate_start_hook();
    f_eventcount = 0;                  /* events live for one update [ASSUMED] */
}

static void fate_draw_game_over(void)
{
    fate_menu_backdrop(0x832);
    fate_draw_menu_centered(100, "FATE GAME OVER.", -1);
    fate_draw_menu_centered(132, "PLAYER STATUS DEPLETED", 8);
    fate_draw_menu_centered(156, "PRESS ENTER OR ESC TO EXIT", 8);
    nextpage();
}

static void fate_usage(void)
{
    puts("FATE (13Duke port) usage:  13duke [map]");
    puts("  maps: nukeland v15 security alter power power2 basment start tst08..tst24 doors");
    puts("  default map: start; -menu forces intro/main menu/difficulty screen");
    puts("  keys: Up/Down move, Left/Right turn, RightAlt+Left/Right strafe,");
    puts("        comma/period strafe, LeftShift run, R run lock, A jump, Z crouch,");
    puts("        PgUp/PgDn look, Home centre view, Ctrl/LeftAlt primary/secondary attack,");
    puts("        1 fists, 2-4 select unlocked weapons, Space open/close, F1 overlay, F8 god mode (inventory override), G hold+release = grenade,");
    puts("        Esc menu (Esc again resumes)");
}

int fate_main(int argc, char **argv)
{
    char selection[80], mapfile[100];
    long px = 0, py = 0, pz = 0;
    short pang = 0, psect = 0;
    long lastmove, lastanim;
    int i, quit = 0, force_menu = 0;

    selection[0] = 0;
    for (i = 1; i < argc; i++)
    {
        if (argv[i][0] == '-' || argv[i][0] == '/')
        {
            if (!fate_stricmp(argv[i] + 1, "help") || argv[i][1] == '?' ||
                argv[i][1] == 'h' || argv[i][1] == 'H')
            { fate_usage(); return 0; }
            if (!fate_stricmp(argv[i] + 1, "menu"))
            { force_menu = 1; continue; }
            continue;
        }
        if (!selection[0]) { strncpy(selection, argv[i], 79); selection[79] = 0; }
    }

    printf("*** FATE (October 1996 demo) on 13Duke ***\n");

    /* Duke's main() does this before anything touches video; fate_main() is
     * called ahead of it, so it must be repeated here.  It runs
     * SDL_Init(SDL_INIT_VIDEO); without it SDL's current_video is NULL and
     * setgamemode() crashes inside SDL.dll. */
    _platform_init(argc, argv, "Fate", "Fate");
    setmmxoverlay(getenv("BUILD_NOPENTIUM") == NULL);

    if (initgroupfile("stuff.dat") == -1)        /* startup_strings.c */
        puts("FATE: stuff.dat not found, using loose files");
    if (!selection[0]) strcpy(selection, "start");
    if (fate_select_map(selection, mapfile) < 0)
    {
        puts("\nNot a valid Map name");            /* main_load_error */
        uninitgroupfile();
        return 1;
    }

    KB_Startup();
    initengine();
    if (!paletteloaded)
    {
        fprintf(stderr, "FATE: TABLES.DAT or PALETTE.DAT could not be loaded; refusing to render with incomplete graphics tables.\n");
        KB_Shutdown();
        uninitengine();
        uninitgroupfile();
        return 1;
    }
    if (inittimer(TICRATE) < 0)                    /* 120 Hz */
    {
        fprintf(stderr, "FATE: could not initialize the 120 Hz timer\n");
        KB_Shutdown();
        uninitengine();
        uninitgroupfile();
        return 1;
    }

    puts("Loading art header.");
    if (loadpics("tiles000.art", "\0") < 0)
    {
        fprintf(stderr, "FATE: failed to load ART resources (TILES000.ART..).\n");
        uninittimer();
        KB_Shutdown();
        uninitengine();
        uninitgroupfile();
        return 1;
    }
    fate_init_sequences();

    if (setgamemode(ScreenMode, ScreenWidth, ScreenHeight) < 0)
    {
        fprintf(stderr, "FATE: requested video mode failed; trying 320x200.\n");
        ScreenMode = 2; ScreenWidth = 320; ScreenHeight = 200;
        if (setgamemode(ScreenMode, ScreenWidth, ScreenHeight) < 0)
        {
            fprintf(stderr, "FATE: could not initialize an 8-bit video mode.\n");
            uninittimer();
            KB_Shutdown();
            uninitengine();
            uninitgroupfile();
            return 1;
        }
    }
    setview(0, 0, xdim - 1, ydim - 1);
    setbrightness(0, (unsigned char *)palette);
    fate_audio_init();
    fate_text_init();

    /* No map argument: run the recovered Fate presentation cards and the
     * first-pass menu before entering the default START board. */
    if (argc <= 1 || force_menu)
    {
        int menu_result;
        fate_show_intro();
        for (;;)
        {
            menu_result = fate_menu(0);
            if (!menu_result)
            {
                fate_text_shutdown();
                fate_audio_shutdown();
                uninittimer();
                KB_Shutdown();
                uninitengine();
                uninitgroupfile();
                return 0;
            }
            if (fate_difficulty_menu()) break;
        }
        strcpy(selection, "start");
        if (fate_select_map(selection, mapfile) < 0)
        {
            fate_text_shutdown();
            fate_audio_shutdown();
            uninittimer();
            KB_Shutdown();
            uninitengine();
            uninitgroupfile();
            return 1;
        }
    }

    /* initialize_destination (board_loader.asm 0x26a2a) */
    for (i = 0; i < MAXSPRITES; i++)
        sprite[i].hitag = sprite[i].lotag = sprite[i].extra = 0;

    {
        char resolved_map[100];
        if (fate_resolve_map_file(mapfile, resolved_map, sizeof(resolved_map)))
            strcpy(mapfile, resolved_map);
    }
    if (loadboard(mapfile, &px, &py, &pz, &pang, &psect) < 0)
    {
        fate_text_shutdown();
        fate_audio_shutdown();
        uninittimer();
        KB_Shutdown();
        uninitengine();
        uninitgroupfile();
        printf("\nCould not load %s\n", mapfile);
        return 1;
    }
    f_x = px; f_y = py; f_ang = pang; f_sect = psect;
    f_z = sector[f_sect].floorz - 8192;              /* 0x26bc7 */
    f_horiz = 100;
    f_vz = 0;
    f_vertical_timer = 0;
    f_vertical_water_timer = 0;
    f_vertical_until = 0;
    f_defer_mode_change = f_force_attack_frame = 0;
    f_entry_hit_x = f_entry_hit_y = 0;
    f_movecount = f_seqcount = f_eventcount = 0;
    f_projectile_count = 0;
    memset(f_level_modified, 0, sizeof(f_level_modified));
    f_level_changed = 0;
    /* Exact initialized DATA bytes at DS:0x12d84: angle=1024, scale=1,
     * limit=64, idle=1. These values matter even before the first move. */
    f_wpn_bob_angle = 0x400;
    f_wpn_bob_scale = 1;
    f_wpn_bob_limit = 64;
    f_wpn_idle = 1;
    f_hook_guard = f_hook_done = 0; f_hook_prev = 0;
    f_icon_left = f_icon_mid = f_icon_right = 0; f_use_held = 0;
    f_inventory_open = 0; f_inventory_held_item = 0;
    f_inventory_cursor_x = 99; f_inventory_cursor_y = 46;
    f_inventory_mouse_latched = 0;
    f_inventory_mouse_frac_x = f_inventory_mouse_frac_y = 0;
    randomseed = 17L;
    fate_init_board_sprites(0);
    fate_register_doors();
    fate_actor_load_board(f_level);
    fate_init_crushers();
    updatesector(f_x, f_y, &f_sect);
    if (f_sect < 0) f_sect = psect;
    f_previous_sector = f_sect;

    lastmove = lastanim = totalclock;
    while (!quit)
    {
        short mx = 0, my = 0, mb = 0;
        _handle_events();
        sampletimer(); /* Advance totalclock; Fate updates are clock-driven. */
        if (f_player_dead)
        {
            fate_draw_game_over();
            if (KB_KeyPressed(sc_Return) || KB_KeyPressed(sc_Space) || KB_KeyPressed(sc_Escape))
            {
                KB_ClearKeyDown(sc_Return); KB_ClearKeyDown(sc_Space); KB_ClearKeyDown(sc_Escape);
                quit = 1;
            }
            _idle();
            continue;
        }
        if (KB_KeyPressed(sc_Escape))                /* inventory closes before game menu */
        {
            KB_ClearKeyDown(sc_Escape);
            if (f_inventory_open)
            {
                f_inventory_open = 0;
                f_inventory_mouse_latched = 0;
                f_inventory_mouse_frac_x = f_inventory_mouse_frac_y = 0;
                lastmove = lastanim = totalclock;
                continue;
            }
            if (fate_menu(1) == 0) break;            /* QUIT confirmed */
            lastmove = lastanim = totalclock;        /* do not replay paused time */
            f_wpn_tick = totalclock;
            f_wpn_pending_action = 0;
            f_primary_latched = KB_KeyPressed(sc_LeftControl);
            f_secondary_latched = KB_KeyPressed(sc_LeftAlt);
            f_mouse_dx = 0;
            f_use_held = 1;                          /* swallow a held use key */
            continue;
        }
        if (KB_KeyPressed(sc_F1)) { KB_ClearKeyDown(sc_F1); f_overlay ^= 1; }
        if (KB_KeyPressed(sc_F8))
        {
            KB_ClearKeyDown(sc_F8);
            f_override_request = 1;          /* key_state[F8] -> inventory_override_request */
        }

        getmousevalues(&mx, &my, &mb);
        if (f_inventory_open)
            fate_inventory_mouse_update(mx, my, mb);
        else
            f_mouse_dx += mx;

        while (totalclock - lastmove >= 3)          /* 40 Hz movement clock */
        {
            lastmove += 3;
            fate_tick();
            if (f_player_dead)
            {
                lastmove = lastanim = totalclock;
                break;
            }
            if (f_level_changed)
            {
                strcpy(selection, fate_levels[f_level]);
                f_level_changed = 0;
                lastmove = lastanim = totalclock;
                break;
            }
        }
        while (totalclock - lastanim >= 12)         /* 10 Hz object animation */
        {
            lastanim += 12;
            fate_advance_sequences();
        }
        fate_render(selection);
        _idle(); /* Yield briefly and keep the SDL window responsive. */
    }

    fate_text_shutdown();
    fate_audio_shutdown();
    uninittimer();
    KB_Shutdown();
    uninitengine();
    uninitgroupfile();
    return 0;
}
