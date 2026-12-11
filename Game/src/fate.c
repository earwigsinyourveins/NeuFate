/* fate.c -- Fate (October 18 1996 DOS demo) game layer for the 13Duke port.
 *
 * Ported from the Fate-RE reconstruction.  Every routine below names the
 * Fate-RE source it came from and the original FATE.EXE address where known.
 * Items marked [ASSUMED] are guesses that have not been checked against the
 * original binary (no demo assets were available when this was written);
 * items marked [STUB] are known-missing.  See FATE-PORT.md.
 *
 * The Build engine itself is *not* ported here: 13Duke already carries a C
 * Build engine, and Fate-RE's engine sources are a disassembly of the same
 * October 1995 snapshot.  This file is only the game layer on top of it.
 */
#include "duke3d.h"
#include "fate.h"
#include <string.h>
#include <stdio.h>

extern int32 ScreenMode, ScreenWidth, ScreenHeight;   /* config.c */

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

/* ------------------------------------------------------------------------ */
/*  Game state                                                               */
/* ------------------------------------------------------------------------ */
static long  f_x, f_y, f_z;            /* player eye position                */
static short f_ang, f_sect;
static long  f_horiz = 100;
static long  f_vz;                     /* vertical velocity (DS motion_state_62f4c) */
static long  f_input_word;             /* DS:0x5ac8f                         */
static int   f_always_run;             /* DS:0x203e "toggled_word"           */
static signed char f_in_fwd, f_in_str, f_in_turn;       /* 5ac8c/8d/8e       */
static long  f_kb_fwd, f_kb_str, f_kb_turn;             /* accumulators      */
static long  f_turn_ring[17];
static int   f_turn_idx;
static long  f_mouse_dx;
static unsigned char f_flags;          /* DS:0x203c (bit 0 set by START hook) */

static short f_movelist[FATE_MAXMOVING + 1];  static short f_movecount;
static short f_seqlist[FATE_MAXACTIVESEQ + 1]; static short f_seqcount;
typedef struct { short sprite; unsigned short encoded; } FateEvent;
static FateEvent f_events[FATE_MAXEVENTS + 1]; static short f_eventcount;
static short f_sprmap[MAXSPRITES];     /* "mapping"; -1 = no actor record    */

/* START-hook latches: DS:0x12844 guard, 0x12840 done, previous occupation */
static long  f_hook_guard, f_hook_done;
static short f_hook_prev;
static const short f_hook_sectors[16] =
    { 87, 76, 75, 74, 72, 86, 80, 79, 78, 77, 56, 57, 58, 59, 60, 159 };

#define FATE_TPS 3                     /* ticks_per_step: 3 timer ticks/move */

/* [STUB] Fate's sound archive / mixer are not hooked up yet.  The ids are the
 * original sound numbers, so wiring them to audio later is mechanical. */
static void fate_sound(long id, long x, long y, long flags)
{ (void)id; (void)x; (void)y; (void)flags; }

/* [STUB] 0x28710 activate_sector(): per-board registered sector table with
 * door/lift animation.  Needs sector_activation.asm (1012 lines). */
static void fate_activate_sector(short s) { (void)s; }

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

    /* debris: 12 pieces of {type, spread, speed, flag}.  Piece templates
     * (sprite_templates[], spawn_template_sprite.c) are not recovered yet, so
     * pieces are not spawned.  The random numbers are still consumed in the
     * original order so the rand() stream stays aligned.  [STUB] */
    for (i = 0; i < 12; i++)
    {
        type = fate_seqdef[seq].debris[i][0];
        if (!type) return;
        xsign = (fate_rand() & 1) ? -1 : 1;
        ysign = (fate_rand() & 1) ? -1 : 1;
        sect = sp->sectnum;
        speed  = fate_seqdef[seq].debris[i][2];
        spread = fate_seqdef[seq].debris[i][1];
        (void)xsign; (void)ysign; (void)sect; (void)spread;
        if (speed)
        {
            (void)fate_rand(); (void)fate_rand();        /* x,y offsets   */
            (void)fate_rand(); (void)fate_rand(); (void)fate_rand(); /* vel */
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
    int mode = 0;                           /* fists  [ASSUMED] */

    vx = sintable[(f_ang + 512) & 2047] >> 5;
    vy = sintable[f_ang & 2047] >> 5;
    vz = (100 - f_horiz) << 6;
    hitscan(f_x, f_y, f_z + 2048, f_sect, vx, vy, vz,
            &hs, &hw, &hsp, &hx, &hy, &hz, CLIPMASK1);   /* mask [ASSUMED] */
    if (hs < 0) return;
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
             sp->clipdist << 1, height, height, 0);
    if (sect >= 0 && sect != sp->sectnum) changespritesect(s, sect);
    savedcstat = sp->cstat;
    sp->cstat &= ~1;
    getzrange(x, y, z, sect, &ceilz, &ceilhit, &florz, &florhit,
              sp->clipdist << 1, 0);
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
/*  Ported: gravity, clipmove, wall reflection, sector change, floor bounce, */
/*  settle -> start_sequence, scatter off sprites, event append.             */
/*  [STUB] the impact-tile effects for tiles 0x23e/0x262/0x353 and the tail  */
/*  of the routine after the event check are not ported.  [ASSUMED] the wall */
/*  reflection uses an analytic reflection, not the original fixed-point.    */
/* ------------------------------------------------------------------------ */
static void fate_move_sprites(void)
{
    short i = 1;
    while (i <= f_movecount)
    {
        short s = f_movelist[i];
        spritetype *sp = &sprite[s];
        long height, ret, hit = 0, florhitval = 0, savedz;
        long ceilz, ceilhit, florz, florhit;
        short sect, savedcstat, removed = 0;

        height = (sp->cstat & 128) ? (tilesizy[sp->picnum] * sp->yrepeat * 2) : 0;

        sp->z += sp->zvel * FATE_TPS;
        sp->zvel = (short)(sp->zvel + FATE_TPS * 100);
        sect = sp->sectnum;
        {
            long x = sp->x, y = sp->y, z = sp->z;
            ret = clipmove(&x, &y, &z, &sect,
                           ((long)sp->xvel << 9) * FATE_TPS,
                           ((long)sp->yvel << 9) * FATE_TPS,
                           sp->xrepeat << 1, height, height, 0);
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
                long len = ksqrt(dx * dx + dy * dy);
                if (len > 0)
                {
                    /* v' = 2(v.d)d - v, then negated like the original's
                     * pre-negated inputs: bounce back off the wall */
                    long vx = sp->xvel, vy = sp->yvel;
                    long dot = (vx * dx + vy * dy) / len;
                    long rx = (2 * dot * dx) / len - vx;
                    long ry = (2 * dot * dy) / len - vy;
                    sp->xvel = (short)(rx);
                    sp->yvel = (short)(ry);
                }
            }
        }
        if (sect >= 0 && sect != sp->sectnum) changespritesect(s, sect);

        if (sp->zvel >= 0)
        {
            savedcstat = sp->cstat;
            sp->cstat &= ~1;
            getzrange(sp->x, sp->y, sp->z, sp->sectnum, &ceilz, &ceilhit,
                      &florz, &florhit, sp->xrepeat << 1, 0);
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
                            {
                                fate_remove_sprite(s);
                                removed = 1;
                            }
                            else
                            {
                                sp->xvel = sp->yvel = sp->zvel = 0;
                                sp->z = florz - height;
                                sp->extra &= ~0x4000;
                                f_movelist[i] = f_movelist[f_movecount];
                                f_movecount--;
                                removed = 1;
                                fate_start_sequence(s);
                            }
                        }
                    }
                }
            }
        }
        (void)savedz; (void)ceilz; (void)ceilhit;

        if (hit && !removed && (sp->hitag & 0x200))
            fate_append_event(s, (unsigned short)hit);

        if (!removed) i++;
        /* when an entry was swapped out, the swapped-in sprite is processed
         * at index i on the next loop turn, as Fate's list compaction does */
    }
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

    cur = 0;
    if (numsectors > 150)
        for (i = headspritesect[150]; i >= 0; i = nextspritesect[i]) cur = 1;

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
                f_flags |= 1;
                if (numwalls > 761) wall[761].picnum = 1673;
            }
        }
}

/* ------------------------------------------------------------------------ */
/*  Input  -- collect_input.asm (0x2d51a), keyboard part                     */
/*  Acceleration 12 fwd / 24 strafe / 48 turn, drag 6 / 6 / 36, outputs      */
/*  clamped -120..119 / -120..119 / -112..111, exactly as in the original.   */
/*  Key bindings are mine ([ASSUMED]); Fate reads them from its config.      */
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
    int strafe_mod = KB_KeyPressed(sc_LeftAlt);
    int left  = KB_KeyPressed(sc_LeftArrow);
    int right = KB_KeyPressed(sc_RightArrow);
    long acc = FATE_STRAFE_STEP * 4 - FATE_STRAFE_STEP;      /* 24 */

    f_input_word = 0;
    if (KB_KeyPressed(sc_Space))   f_input_word |= 0x01;     /* jump   */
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
    if (KB_KeyPressed(sc_A))
        f_kb_str = (f_kb_str + acc < FATE_STRAFE_LIMIT) ? f_kb_str + acc : FATE_STRAFE_LIMIT;
    if (KB_KeyPressed(sc_D))
        f_kb_str = (f_kb_str - acc > -FATE_STRAFE_LIMIT) ? f_kb_str - acc : -FATE_STRAFE_LIMIT;

    fate_decay(&f_kb_turn, 0x24);
    fate_decay(&f_kb_str, 6);
    fate_decay(&f_kb_fwd, 6);

    f_in_fwd  = (signed char)fate_clamp(f_kb_fwd, -0x78, 0x77);
    f_in_str  = (signed char)fate_clamp(f_kb_str, -0x78, 0x77);
    f_in_turn = (signed char)fate_clamp(f_kb_turn, -0x70, 0x6f);
}

/* ------------------------------------------------------------------------ */
/*  Player motion  -- player_motion.asm (0x2b3ed), docs/GAMEPLAY.md          */
/* ------------------------------------------------------------------------ */
static void fate_player_motion(void)
{
    long run = (f_input_word & 0x100) != 0;
    long scale = (f_always_run || run) ? 8 : 4;
    long xv = 0, yv = 0, ret;
    long ceilz, ceilhit, florz, florhit, target;

    if (f_in_fwd || f_in_str)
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
        ret = clipmove(&f_x, &f_y, &f_z, &f_sect, xv, yv, 128, 3000, 5000, 0);
        if (ret && (ret & 0xffff) >= 0xc000)
            fate_move_listed_sprite((short)((ret & 0xffff) - 0xc000), xv, yv);
    }

    pushmove(&f_x, &f_y, &f_z, &f_sect, 128, 1024, 1024, 0);
    getzrange(f_x, f_y, f_z, f_sect, &ceilz, &ceilhit, &florz, &florhit, 127, 0);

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

    /* vertical: standing eye target floor-9216; clamp near ceilings */
    target = florz - 0x2400;
    if (target < ceilz + 0x1000) target = (ceilz + florz) >> 1;

    if ((f_input_word & 1) && florz - 0x2400 <= f_z)         /* jump   */
    {
        target -= 0x2000;
        if (run) target -= 0x2000;
    }
    if (f_input_word & 2)                                     /* crouch */
    {
        target += 0xc00;
        if (run) target += 0xc00;
    }

    if (target > f_z) f_vz += 96;
    else              f_vz = ((target - f_z) * 3) >> 5;

    f_z += f_vz;
    if (f_z > sector[f_sect].floorz) f_z = sector[f_sect].floorz - 0x400;
    if (florz - 0x400 < f_z)  { f_z = florz - 0x400;  f_vz = 0; }
    if (ceilz + 0x400 > f_z)  { f_z = ceilz + 0x400;  f_vz = 0; }
    if (sector[f_sect].floorz - 0x400 < f_z) f_z = sector[f_sect].floorz - 0x400;
}

/* ------------------------------------------------------------------------ */
/*  Board setup  -- board_setup.asm: tagged object initialization            */
/* ------------------------------------------------------------------------ */
static void fate_init_board_sprites(void)
{
    int i;
    for (i = 0; i < MAXSPRITES; i++)
    {
        f_sprmap[i] = -1;
        if (sprite[i].statnum >= MAXSTATUS) continue;
        if ((sprite[i].lotag & 255) == 100)
        {
            /* centre movable objects, block + centred + hitscan-blocking */
            sprite[i].z -= (long)sprite[i].yrepeat * tilesizy[sprite[i].picnum] * 2;
            sprite[i].cstat |= 0x181;
        }
    }
}

/* ------------------------------------------------------------------------ */
/*  Frame                                                                    */
/* ------------------------------------------------------------------------ */
static int f_overlay = 0;

/* The reconstructed demo's status panel is an assembly routine which depends
 * on the original DOS data segment and inventory tables.  Until those data
 * structures are ported, show only facts that exist in this port; do not
 * invent health, ammo, or weapon values. */
static void fate_draw_status_hud(const char *mapname)
{
    char buf[82];
    sprintf(buf, "FATE  %s", mapname);
    printext256(4, 4, 31, -1, buf, 0);
    sprintf(buf, "SECTOR %d   POS %ld %ld", (int)f_sect, f_x, f_y);
    printext256(4, ydim - 12, 31, -1, buf, 0);
}

static void fate_render(const char *mapname)
{
    char buf[82];
    drawrooms(f_x, f_y, f_z, f_ang, f_horiz, f_sect);
    drawmasks();
    fate_draw_status_hud(mapname);
    if (f_overlay)
    {
        sprintf(buf, "objs moving %d  seq %d  hook %d", (int)f_movecount,
                (int)f_seqcount, (int)f_hook_done);
        printext256(2, 16, 31, -1, buf, 0);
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
        if (KB_KeyPressed(sc_Escape) || KB_KeyPressed(sc_Return) ||
            KB_KeyPressed(sc_Space) || KB_KeyPressed(sc_UpArrow) ||
            KB_KeyPressed(sc_DownArrow))
        {
            KB_ClearKeyDown(sc_Escape);
            KB_ClearKeyDown(sc_Return);
            KB_ClearKeyDown(sc_Space);
            KB_ClearKeyDown(sc_UpArrow);
            KB_ClearKeyDown(sc_DownArrow);
            return 1;
        }
    }
    return 0;
}

static void fate_show_intro(void)
{
    int i;
    long deadline;
    for (i = 0; i < 15; i++)
    {
        clearview(0);
        rotatesprite((long)(xdim / 2) << 16, (long)(ydim / 2) << 16,
                     65536, 0, fate_intro_tiles[i], 0, 0, 2,
                     0, 0, xdim - 1, ydim - 1);
        nextpage();
        deadline = totalclock + (long)fate_intro_durations[i] * 120;
        if (fate_wait_for_key_or_timeout(deadline)) break;
    }
}

/* Functional first-pass menu based on the enabled entries in
 * main_menu_records.asm. Options is intentionally limited to the one player
 * setting currently represented by this port (always-run). */
static int fate_menu(void)
{
    static const char *items[] = { "NEW GAME", "OPTIONS", "HELP", "QUIT" };
    int selected = 0;
    for (;;)
    {
        int i;
        char line[82];
        clearview(0);
        rotatesprite((long)(xdim / 2) << 16, (long)(ydim / 2) << 16,
                     65536, 0, 2104, 0, 0, 2,
                     0, 0, xdim - 1, ydim - 1);
        printext256((xdim / 2) - 48, 62, 31, -1, "FATE", 0);
        for (i = 0; i < 4; i++)
        {
            sprintf(line, "%c %s", i == selected ? '>' : ' ', items[i]);
            printext256((xdim / 2) - 48, 88 + i * 14,
                        i == selected ? 31 : 24, -1, line, 0);
        }
        printext256(8, ydim - 18, 24, -1,
                    "UP/DOWN SELECT   ENTER CONFIRM   ESC QUIT", 0);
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
            if (selected == 0) return 1;
            if (selected == 1)
            {
                clearview(0);
                sprintf(line, "ALWAYS RUN: %s", f_always_run ? "ON" : "OFF");
                printext256(16, 70, 31, -1, "OPTIONS", 0);
                printext256(16, 94, 31, -1, line, 0);
                printext256(16, 118, 24, -1,
                            "ENTER TO TOGGLE - ESC TO RETURN", 0);
                nextpage();
                while (!KB_KeyPressed(sc_Escape) &&
                       !KB_KeyPressed(sc_Return) &&
                       !KB_KeyPressed(sc_Space))
                {
                    _handle_events();
                    sampletimer();
                }
                if (KB_KeyPressed(sc_Return) || KB_KeyPressed(sc_Space))
                    f_always_run = !f_always_run;
                KB_ClearKeyDown(sc_Escape);
                KB_ClearKeyDown(sc_Return);
                KB_ClearKeyDown(sc_Space);
            }
            else if (selected == 2)
            {
                clearview(0);
                printext256(16, 54, 31, -1, "CONTROLS", 0);
                printext256(16, 78, 24, -1, "ARROWS  MOVE / TURN", 0);
                printext256(16, 92, 24, -1, "A / D   STRAFE", 0);
                printext256(16, 106, 24, -1, "CTRL    MELEE (PORT INCOMPLETE)", 0);
                printext256(16, 120, 24, -1, "SPACE   JUMP    Z CROUCH", 0);
                printext256(16, 146, 24, -1, "PRESS ENTER OR ESC TO RETURN", 0);
                nextpage();
                while (!KB_KeyPressed(sc_Escape) &&
                       !KB_KeyPressed(sc_Return) &&
                       !KB_KeyPressed(sc_Space) &&
                       !KB_KeyPressed(sc_UpArrow) &&
                       !KB_KeyPressed(sc_DownArrow))
                {
                    _handle_events();
                    sampletimer();
                }
                KB_ClearKeyDown(sc_Escape);
                KB_ClearKeyDown(sc_Return);
                KB_ClearKeyDown(sc_Space);
                KB_ClearKeyDown(sc_UpArrow);
                KB_ClearKeyDown(sc_DownArrow);
            }
            else return 0;
        }
    }
}

static void fate_tick(void)
{
    fate_collect_input();
    fate_player_motion();
    if (KB_KeyPressed(sc_LeftControl)) { KB_ClearKeyDown(sc_LeftControl); fate_melee(); }
    fate_move_sprites();
    fate_start_hook();
    f_eventcount = 0;                  /* events live for one update [ASSUMED] */
}

static void fate_usage(void)
{
    puts("FATE (13Duke port) usage:  13duke [map]");
    puts("  maps: nukeland v15 security alter power power2 basment start tst08..tst24 doors");
    puts("  default map: start");
    puts("  keys: Up/Down move, Left/Right turn, A/D strafe, Alt+Left/Right strafe,");
    puts("        Shift run, Space jump, Z crouch, PgUp/PgDn look, Ctrl punch,");
    puts("        F1 overlay, Esc quit");
}

int fate_main(int argc, char **argv)
{
    char selection[80], mapfile[100];
    long px = 0, py = 0, pz = 0;
    short pang = 0, psect = 0;
    long lastmove, lastanim;
    int i, quit = 0;

    selection[0] = 0;
    for (i = 1; i < argc; i++)
    {
        if (argv[i][0] == '-' || argv[i][0] == '/')
        {
            if (!fate_stricmp(argv[i] + 1, "help") || argv[i][1] == '?' ||
                argv[i][1] == 'h' || argv[i][1] == 'H')
            { fate_usage(); return 0; }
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
    if (!tablesloaded || !paletteloaded)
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

    /* No map argument: run the recovered Fate presentation cards and the
     * first-pass menu before entering the default START board. */
    if (argc <= 1)
    {
        fate_show_intro();
        if (!fate_menu())
        {
            uninittimer();
            KB_Shutdown();
            uninitengine();
            uninitgroupfile();
            return 0;
        }
        strcpy(selection, "start");
        if (fate_select_map(selection, mapfile) < 0)
        {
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

    if (loadboard(mapfile, &px, &py, &pz, &pang, &psect) < 0)
    {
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
    f_movecount = f_seqcount = f_eventcount = 0;
    f_hook_guard = f_hook_done = 0; f_hook_prev = 0; f_flags = 0;
    fate_init_board_sprites();
    updatesector(f_x, f_y, &f_sect);
    if (f_sect < 0) f_sect = psect;

    lastmove = lastanim = totalclock;
    while (!quit)
    {
        short mx = 0, my = 0, mb = 0;
        _handle_events();
        sampletimer(); /* Advance totalclock; Fate updates are clock-driven. */
        if (KB_KeyPressed(sc_Escape)) break;
        if (KB_KeyPressed(sc_F1)) { KB_ClearKeyDown(sc_F1); f_overlay ^= 1; }

        getmousevalues(&mx, &my, &mb);
        f_mouse_dx += mx;

        while (totalclock - lastmove >= 3)          /* 40 Hz movement clock */
        {
            lastmove += 3;
            fate_tick();
        }
        while (totalclock - lastanim >= 12)         /* 10 Hz object animation */
        {
            lastanim += 12;
            fate_advance_sequences();
        }
        fate_render(selection);
        _idle(); /* Yield briefly and keep the SDL window responsive. */
    }

    uninittimer();
    KB_Shutdown();
    uninitengine();
    uninitgroupfile();
    return 0;
}
