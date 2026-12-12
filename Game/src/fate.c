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
/* Player status shown on the HUD (status_panel.asm).  Initial values from
 * board_setup.asm (health 0x3e8 tenths) and actor_initial_state.asm (primary
 * inventory counts at DS:0x2277 = 1,1,0,...; selected weapon DS:0x2be2 = 0). */
static long  f_health_tenths = 1000;   /* DS:0x6319c, shown /10, cap 1000 */
static long  f_armor_tenths  = 0;      /* DS:0x2263,  shown /10           */
static short f_effect_count  = 0;      /* DS:0x225d  (top-left number)    */
static short f_selected_weapon = 0;    /* DS:0x2be2                       */
static short f_weapon_stock[8] = { 1, 1, 0, 0, 0, 0, 0, 0 };   /* DS:0x2277 */

static int   f_wpn_state;              /* weapon_animation_state: 0 idle, 4 primary attack */
static int   f_wpn_tile;               /* weapon_tile: 0 = nothing drawn      */
static long  f_wpn_tick;               /* last_frame_tick                     */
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

/* Build-style sector/wall animations (animation.c / advance_animation.c) */
#define FATE_MAXANIM 512
static long *f_animptr[FATE_MAXANIM];
static long  f_animgoal[FATE_MAXANIM], f_animvel[FATE_MAXANIM], f_animacc[FATE_MAXANIM];
static long  f_animcnt;

/* on-screen message (stand-in for select_item()'s inventory prompt) */
static char  f_msg[82];
static long  f_msg_until;
static int   f_use_held;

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

/* Fate's 1995 Build engine had no clip masks: cliptype 0 simply meant "blocking
 * sprites (cstat bit 0) and walls stop you".  13Duke's newer engine reads the
 * argument as (spritemask<<16)|wallmask, so a literal 0 would make every
 * sprite non-solid.  CLIPMASK0 is the equivalent of the old cliptype 0. */
#define FATE_CLIP CLIPMASK0
#define FATE_TPS 3                     /* ticks_per_step: 3 timer ticks/move */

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
static int  fate_dev_freq = 22050, fate_dev_chan = 2;
static int  fate_chan_snd[FATE_SND_CHANNELS];

static int fate_open_sound_archive(void)
{
    static const char *names[] = { "sounds", "SOUNDS", "Sounds" };
    unsigned char idx[4096];
    long size;
    int i;

    for (i = 0; i < 3 && !fate_snd_fp; i++) fate_snd_fp = fopen(names[i], "rb");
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

    if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0 ||
        Mix_OpenAudio(22050, AUDIO_S16SYS, 2, 1024) != 0)
    {
        fprintf(stderr, "FATE: audio unavailable: %s\n", Mix_GetError());
        return;
    }
    if (!Mix_QuerySpec(&freq, &fmt, &chan) || fmt != AUDIO_S16SYS ||
        chan < 1 || chan > 2 || freq < 8000)
    {
        fprintf(stderr, "FATE: unsupported mixer format; silent\n");
        Mix_CloseAudio();
        return;
    }
    fate_dev_freq = freq;
    fate_dev_chan = chan;
    Mix_AllocateChannels(FATE_SND_CHANNELS);
    if (!fate_open_sound_archive()) { Mix_CloseAudio(); return; }
    fate_audio_ready = 1;
    printf("FATE: audio ready (%d Hz, %d ch), sounds archive loaded\n", freq, chan);
}

static void fate_audio_shutdown(void)
{
    int i;
    if (!fate_audio_ready) return;
    Mix_HaltChannel(-1);
    for (i = 0; i < FATE_NUMSOUNDS; ++i)
    {
        if (fate_sound_chunks[i]) Mix_FreeChunk(fate_sound_chunks[i]);
        if (fate_sound_bufs[i]) free(fate_sound_bufs[i]);
        fate_sound_chunks[i] = NULL; fate_sound_bufs[i] = NULL;
    }
    if (fate_snd_fp) { fclose(fate_snd_fp); fate_snd_fp = NULL; }
    Mix_CloseAudio();
    SDL_QuitSubSystem(SDL_INIT_AUDIO);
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
                           sp->xrepeat << 1, height, height, FATE_CLIP);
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
                      &florz, &florhit, sp->xrepeat << 1, FATE_CLIP);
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
        { j += f_animvel[i] * FATE_TPS; if (j > f_animgoal[i]) j = f_animgoal[i]; }
        else
        { j -= f_animvel[i] * FATE_TPS; if (j < f_animgoal[i]) j = f_animgoal[i]; }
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
}

/* select_item() shows which key the player is missing; the inventory UI is
 * not ported, so show a short message instead. [STUB] */
static void fate_select_item(int item)
{
    const char *k = (item == 0xf) ? "left" : (item == 0x10) ? "middle" : "right";
    sprintf(f_msg, "You need the %s key", k);
    f_msg_until = totalclock + 360;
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

/* gameplay_update.asm: doors with hitag 1 open when the player is within 1500
 * units of the sector centre and close again once they leave.  (Actors also
 * trigger them in the original; the actor system is not ported.) */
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
        if (near_) { if (f_door_active[i] == 0) fate_activate_sector(s); }
        else if (f_door_active[i] == 1) fate_activate_sector(s);
    }
}

/* dispatch_hit_event.asm: a switch fires every sector with matching hitag and
 * starts the sequence of every sprite with that hitag.
 * [ASSUMED] classify_sector_hit()/handle_board_hit() (level scripts) are
 * not recovered; every match is treated as a plain activation. */
static void fate_dispatch_hit(int hit)
{
    short i;
    for (i = 0; i < numsectors; i++)
        if (sector[i].hitag == hit) fate_activate_sector(i);
    for (i = 0; i < MAXSPRITES; i++)
        if (sprite[i].statnum < MAXSTATUS && (sprite[i].hitag & 255) == hit &&
            (sprite[i].lotag & 0xff00))
            fate_start_sequence(i);
}

/* player_motion.asm .check_use_input: neartag within 1024, tag search 3. */
static void fate_use(void)
{
    short ns = -1, nw = -1, nsp = -1;
    long nd = 0;
    neartag(f_x, f_y, f_z, f_sect, f_ang, &ns, &nw, &nsp, &nd, 1024, 3);
    if (ns == -1 && (sector[f_sect].lotag | (sector[f_sect].hitag & 255)))
        ns = f_sect;
    if (ns >= 0 && (sector[ns].hitag & 255) == 0)
        fate_activate_sector(ns);

    if (nw >= 0 && wall[nw].lotag == 2)              /* wall switch */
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
                f_icon_right |= 1;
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
        ret = clipmove(&f_x, &f_y, &f_z, &f_sect, xv, yv, 128, 3000, 5000, FATE_CLIP);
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

/* Fists: weapon slot 0.  Ported from weapon_animation.asm (state machine) and
 * draw_weapon_overlay.asm / gameplay_frame.asm (placement).
 *  - weapon_animation_tables.asm: the per-frame (x,y) offsets are indexed by
 *    tile - 1053; the primary attack uses tiles 1057..1059 -> (25,109),
 *    (0,133), (12,160).
 *  - draw_weapon_overlay.asm calls rotatesprite(((phase>>8) + x - 16) << 16,
 *    (bob + y + 9) << 16, 0x10000, 0, tile, -64, 0, dastat 0x12, window).
 *    dastat bit 4 (16) zeroes the ART hotspot, so (sx,sy) is the sprite's
 *    TOP-LEFT corner, not its centre.  That puts the 150x91 frame 1057 at
 *    (9,118) so it reaches the bottom edge, 1058 at (-16,142), 1059 at (-4,169).
 *  - the frame advances one tile each time the free-running clock has moved
 *    more than 6 ticks; after 1059 the weapon returns to its ready tile (0 for
 *    fists = nothing drawn).
 * [STUB] walking bob ([12d84]/[12d88]) is not ported, so it is drawn steady;
 * the shared word for frame 0's X (DS:0x12868) is unknown but frame 0 is not a
 * fist frame. */
static const short fate_wpn0_off[7][2] =
    { {0,106}, {202,108}, {253,124}, {0,0}, {25,109}, {0,133}, {12,160} };

static void fate_weapon_trigger(void)
{
    if (f_wpn_state != 0) return;
    f_wpn_state = 4;
    f_wpn_tile = 1057;                 /* primary_start_tile; fire frame == start */
    fate_melee();                      /* fire_player_projectile(type 0) */
}

static void fate_weapon_update(void)
{
    int advance = 0;
    if (totalclock - f_wpn_tick > 6) { f_wpn_tick = totalclock; advance = 1; }
    if (f_wpn_state == 4 && advance)
    {
        if (f_wpn_tile < 1059) f_wpn_tile++;
        else { f_wpn_state = 0; f_wpn_tile = 0; }
    }
}

static void fate_draw_fist(void)
{
    int idx = f_wpn_tile - 1053;
    if (!f_wpn_tile || idx < 0 || idx > 6) return;
    rotatesprite((long)(fate_wpn0_off[idx][0] - 16) * 65536L,
                 (long)(fate_wpn0_off[idx][1] + 9) * 65536L,
                 65536, 0, f_wpn_tile, -64, 0, 0x12,
                 0, 0, xdim - 1, ydim - 1);
}

static void fate_render(const char *mapname)
{
    char buf[82];
    (void)mapname;
    drawrooms(f_x, f_y, f_z, f_ang, f_horiz, f_sect);
    drawmasks();
    fate_draw_status_panel();
    fate_weapon_update();
    fate_draw_fist();
    if (totalclock < f_msg_until && f_msg[0])
        printext256((xdim - (long)strlen(f_msg) * 8) >> 1, ydim - 24, 31, -1, f_msg, 0);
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

static void fate_tick(void)
{
    fate_collect_input();
    fate_player_motion();
    if (KB_KeyPressed(sc_LeftControl)) fate_weapon_trigger();
    fate_move_sprites();
    if (KB_KeyPressed(sc_E) || KB_KeyPressed(sc_Enter))          /* use: on press */
    { if (!f_use_held) { f_use_held = 1; fate_use(); } }
    else f_use_held = 0;
    fate_update_doors();
    fate_doanimations();
    fate_start_hook();
    f_eventcount = 0;                  /* events live for one update [ASSUMED] */
}

static void fate_usage(void)
{
    puts("FATE (13Duke port) usage:  13duke [map]");
    puts("  maps: nukeland v15 security alter power power2 basment start tst08..tst24 doors");
    puts("  default map: start");
    puts("  keys: Up/Down move, Left/Right turn, A/D strafe, Alt+Left/Right strafe,");
    puts("        Shift run, Space jump, Z crouch, PgUp/PgDn look, Ctrl punch, E/Enter use,");
    puts("        F1 overlay, Esc menu (Esc again resumes)");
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

    /* No map argument: run the recovered Fate presentation cards and the
     * first-pass menu before entering the default START board. */
    if (argc <= 1)
    {
        fate_show_intro();
        if (!fate_menu(0))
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
    f_hook_guard = f_hook_done = 0; f_hook_prev = 0;
    f_icon_left = f_icon_mid = f_icon_right = 0; f_use_held = 0;
    fate_init_board_sprites();
    fate_register_doors();
    updatesector(f_x, f_y, &f_sect);
    if (f_sect < 0) f_sect = psect;

    lastmove = lastanim = totalclock;
    while (!quit)
    {
        short mx = 0, my = 0, mb = 0;
        _handle_events();
        sampletimer(); /* Advance totalclock; Fate updates are clock-driven. */
        if (KB_KeyPressed(sc_Escape))                /* ESC: menu, ESC again resumes */
        {
            KB_ClearKeyDown(sc_Escape);
            if (fate_menu(1) == 0) break;            /* QUIT confirmed */
            lastmove = lastanim = totalclock;        /* do not replay paused time */
            f_wpn_tick = totalclock;
            f_mouse_dx = 0;
            f_use_held = 1;                          /* swallow a held use key */
            continue;
        }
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

    fate_audio_shutdown();
    uninittimer();
    KB_Shutdown();
    uninitengine();
    uninitgroupfile();
    return 0;
}
