/* fate_actor.inc -- Fate's actor (enemy) system, textually included by fate.c.
 *
 * Ported from Fate-RE (matching C unless noted):
 *   actor_dispatch.c            dispatch + mode transitions
 *   actor_common.c              recovery, death, melee damage, reaction sound
 *   actor_profile_one_mode_one.c / actor_profile_two_mode_one.c   melee
 *   actor_profile_one_mode_two.c / actor_profile_two_mode_two.c   ranged
 *   actor_profile_*_mode_three..six.asm   patrol + engage wrappers (asm)
 *   actor_movement.c            move_actor (turning near the goal)
 *   sprite_path_motion.c        move_sprite_toward_target (the stepper)
 *   actor_projectile.c          activate_sprite_at_position
 *   projectile_hit.c            apply_projectile_hit (actor/player damage)
 *   restore_board_actor_sprites.c, board_actor_configuration.c (data)
 *
 * NOT ported: the zone router behind route_actor_toward_target
 * (route_sectors.c, sprite_navigation_data.c).  Actors steer straight at the
 * goal with the real stepper and its obstacle-avoidance, so they cannot path
 * around walls the way the original does.  See PATCH-NOTES-ROUND11.md.
 * Every [ASSUMED] below marks a value that is not in the recovered source. */

#include "fate_actor_data.inc"

typedef struct
{
    unsigned char active, template_number, board, profile, mode, prev_mode;
    unsigned char kind, engaged, has_fired, recovery, vis_timer, projectile;
    unsigned char seq_init, blocked;
    short sprite, health, lotag, wp_first, wp_next, tgt_sector, action;
    short avoid_offset, avoid_steps;
    short tiles[9];
    long  z_offset, tgt_x, tgt_y, dest_x, dest_y, turn_x, turn_y;
    long  last_clock, frame_counter;
} FateActor;

static FateActor f_act[FATE_ACTOR_SLOTS];
/* Fate-RE keeps actor state in global actor arrays while removing actor
 * sprites from the outgoing board file.  These per-level snapshots are the
 * equivalent for NeuFate's consolidated FateActor records. */
static FateActor f_saved_actors[26][FATE_ACTOR_SLOTS];
static spritetype f_saved_actor_sprites[26][FATE_ACTOR_SLOTS];
static unsigned char f_saved_actor_valid[26][FATE_ACTOR_SLOTS];
static unsigned char f_saved_actor_sprite_valid[26][FATE_ACTOR_SLOTS];
static short f_act_count;                /* highest used slot + 1            */
static short f_adv_clock;                /* advance_clock                    */
static long  f_adv_last;
static short f_defer_mode;               /* defer_mode_change                */
static short f_force_attack;             /* force_attack_frame               */
static long  f_target_distance;
static short f_actor_hit_timer;          /* player_hit_timer [ASSUMED decay] */

#define FA_UDIFF(a, b) ((long)((unsigned long)(a) - (unsigned long)(b)))
#define FA_SQ(a) ((unsigned long)(a) * (unsigned long)(a))
#define FA_FLOOR(s) (sector[s].floorz)

/* ------------------------------------------------------------------------ */
/*  Small helpers                                                            */
/* ------------------------------------------------------------------------ */
static long fate_abs_l(long v) { return v < 0 ? -v : v; }

/* PLACE_ACTOR(): sit on the destination floor with the actor's z offset */
static void fate_actor_place(FateActor *A, long x, long y, short dest)
{
    spritetype *sp = &sprite[A->sprite];
    sp->x = x;
    sp->y = y;
    sp->z = (long)((unsigned long)sector[dest].floorz + A->z_offset -
                   (unsigned long)sp->yrepeat * tilesizy[sp->picnum] * 2);
    if (dest != sp->sectnum) changespritesect(A->sprite, dest);
}

/* CAN_STEP(): not more than 3072 lower, destination valid and not barred */
static int fate_actor_can_step(spritetype *sp, short dest)
{
    if (dest < 0) return 0;
    return FA_UDIFF(sector[dest].floorz, sector[sp->sectnum].floorz) < 3072 &&
           !(sector[dest].hitag & 0x8000);
}

/* sound pick used when an actor first notices the player (mode 3-6 asm).
 * Keyed on the actor's mode-five tile; 0 = no sound. */
static void fate_actor_sight_sound(FateActor *A)
{
    unsigned short t = (unsigned short)A->tiles[5];
    spritetype *sp = &sprite[A->sprite];
    int snd = 0;
    if (t >= 0x8f8 && t <= 0x966) snd = 0x1f + fate_rand() % 5;
    else if (t == 0x9b8)          snd = 0x38 + fate_rand() % 2;
    else if (t > 0x9b8 && t <= 0xa02) snd = 0x54 + fate_rand() % 3;
    else if (t == 0xa70)          snd = 0x46 + fate_rand() % 3;
    if (snd) fate_sound(snd, sp->x, sp->y, 4);
}

/* ------------------------------------------------------------------------ */
/*  Locomotion: sprite_path_motion.c move_sprite_toward_target()             */
/* ------------------------------------------------------------------------ */
/* The move scale comes from the router (select_sprite_path_target takes it as a
 * parameter) and is not recovered.  Earlier rounds paired an assumed 4 with a
 * step multiplier of 3 (effective 12); the multiplier is really 1, so the scale
 * is raised to 12 to keep the same on-screen actor speed. [ASSUMED] */
#define FATE_ACTOR_SCALE 12

static void fate_actor_step_toward(int a, long tx, long ty, unsigned char scale)
{
    FateActor *A = &f_act[a];
    spritetype *sp = &sprite[A->sprite];
    long x, y, z, xstep, ystep, delta;
    short sect, angle;

    if (A->avoid_offset == 0)
    {
        angle = (short)(getangle(FA_UDIFF(tx, sp->x), FA_UDIFF(ty, sp->y)) & 2047);
        sp->ang = angle;
        xstep = (long)((unsigned long)((unsigned long)((long)sintable[(angle + 512) & 2047] * FATE_TPS) << 2) * scale);
        ystep = (long)((unsigned long)((unsigned long)((long)sintable[angle & 2047] * FATE_TPS) << 2) * scale);
        sect = sp->sectnum;
        x = sp->x; y = sp->y; z = sp->z;
        delta = FA_UDIFF(tx, x);
        if (fate_abs_l(xstep >> 14) > fate_abs_l(delta)) xstep = (long)((unsigned long)delta << 14);
        delta = FA_UDIFF(ty, y);
        if (fate_abs_l(ystep >> 14) > fate_abs_l(delta)) ystep = (long)((unsigned long)delta << 14);
        clipmove(&x, &y, &z, &sect, xstep, ystep, (long)sp->clipdist * 4, 7296, 1000, FATE_CLIP);
        if (fate_abs_l(FA_UDIFF(sp->x, x)) < (FATE_TPS << 3) &&
            fate_abs_l(FA_UDIFF(sp->y, y)) < (FATE_TPS << 3))
            ++A->blocked;
        else
            A->blocked = 0;
        if (A->blocked >= 2)
        {
            long px, py;
            short psect = -1, vis1 = 0, vis2 = 0;
            unsigned long r;
            angle = sp->ang;
            px = sp->x + sintable[angle & 2047] / 32;
            py = sp->y + sintable[(angle + 1536) & 2047] / 32;
            psect = sp->sectnum;
            updatesector(px, py, &psect);
            if (psect >= 0)
                vis1 = (short)cansee(sp->x, sp->y, sp->z, sp->sectnum, px, py, sp->z, psect);
            angle = sp->ang;
            px = sp->x + sintable[(angle + 1024) & 2047] / 32;
            py = sp->y + sintable[(angle + 512) & 2047] / 32;
            psect = sp->sectnum;
            updatesector(px, py, &psect);
            if (psect >= 0)
                vis2 = (short)cansee(sp->x, sp->y, sp->z, sp->sectnum, px, py, sp->z, psect);
            r = (unsigned long)fate_rand();
            if (vis2 == vis1)
            {
                if ((r & 1) == 1) goto negative_offset;
                r = (unsigned long)fate_rand();
                goto positive_offset;
            }
            else if (vis1 == 1)
            {
negative_offset:
                r = (unsigned long)fate_rand();
                r = (r & 0xff) | (((((r >> 8) & 0xff) & 1) + 5) << 8);
                goto store_offset;
            }
positive_offset:
            r = (r & 0xff) | (((((r >> 8) & 0xff) & 1) + 1) << 8);
store_offset:
            r = (r & 0xff) | ((((r >> 8) & 0xff) & 7) << 8);
            A->avoid_offset = (short)r;
            A->avoid_steps = 0;
        }
    }
    if (A->avoid_offset != 0)
    {
        long lt;
        ++A->avoid_steps;
        if (A->avoid_steps >= 24 / (FATE_TPS + 1)) A->avoid_offset = 0;
        sect = sp->sectnum;
        x = sp->x; y = sp->y; z = sp->z;
        angle = (short)(sp->ang + A->avoid_offset);
        xstep = (long)((unsigned long)((unsigned long)((long)sintable[(angle + 512) & 2047] * FATE_TPS) << 2) * scale);
        ystep = (long)((unsigned long)((unsigned long)((long)sintable[angle & 2047] * FATE_TPS) << 2) * scale);
        clipmove(&x, &y, &z, &sect, xstep, ystep, (long)sp->clipdist * 4, 7296, 1000, FATE_CLIP);
        lt = (sect >= 0) ? sector[sect].lotag : 0;
        if (lt == 4 || lt == 256) sect = -1;
    }
    if (sect >= 0)
    {
        sp->x = x;
        sp->y = y;
        sp->z = (long)((unsigned long)sector[sect].floorz + A->z_offset -
                       (unsigned long)((long)tilesizy[sp->picnum] * sp->yrepeat) * 2);
        if (sect != sp->sectnum) changespritesect(A->sprite, sect);
    }
}

/* route_actor_toward_target(): [APPROX] the original resolves a zone route;
 * this steers straight at the goal through the stepper above. */
static void fate_actor_route(int a, long x, long y, short sect)
{
    (void)sect;
    /* the route request is what marks an actor as walking (kind 1), which the
     * attack routines test to pick their walk frames [inferred from use] */
    if (f_act[a].kind != 3 && f_act[a].kind != 4 && f_act[a].kind != 5) f_act[a].kind = 1;
    fate_actor_step_toward(a, x, y, FATE_ACTOR_SCALE);
}

/* actor_movement.c move_actor(): beyond 512 units request a route, otherwise
 * turn in 256-unit steps (once per advance_clock) toward the turning point. */
static void fate_move_actor(int a, long x, long y, int attack_target, long turn_x, long turn_y)
{
    FateActor *A = &f_act[a];
    spritetype *sp = &sprite[A->sprite];
    (void)attack_target;
    if (fate_abs_l(FA_UDIFF(sp->x, x)) > 512 || fate_abs_l(FA_UDIFF(sp->y, y)) > 512)
    {
        fate_actor_route(a, x, y, (short)attack_target);
        return;
    }
    if (!f_adv_clock) return;
    {
        long cur = sp->ang & 2047;
        long want = getangle(FA_UDIFF(turn_x, sp->x), FA_UDIFF(turn_y, sp->y)) & 2047;
        long diff = fate_abs_l(want - cur);
        long step;
        if (diff < 256)
        {
            A->kind = 0;
            sp->ang = (short)want;
            return;
        }
        step = (want > cur) ? 256 : -256;
        if (diff > 1024) step = -step;
        cur = (cur + step) & 2047;
        if (fate_abs_l(want - cur) < 256) cur = want;
        sp->ang = (short)cur;
    }
}

/* ------------------------------------------------------------------------ */
/*  Projectiles: actor_projectile.c activate_sprite_at_position()            */
/* ------------------------------------------------------------------------ */
static void fate_actor_fire(short actor_sprite, long x, long y, long z, short speed, unsigned char type)
{
    spritetype *src = &sprite[actor_sprite];
    long x0 = src->x, y0 = src->y;
    long z0 = FA_UDIFF(src->z, (long)tilesizy[src->picnum] * src->yrepeat);
    long dx = FA_UDIFF(x, x0), dy = FA_UDIFF(y, y0), dz = FA_UDIFF(z, z0);
    long distance = ksqrt((long)(FA_SQ(dx) + FA_SQ(dy)));
    float scale;
    short vx, vy, vz, sect, n;
    long sx, sy;
    int tile, repeat, ang, owner, tag;

    if (x == f_x && y == f_y) f_player_action = 2;
    scale = distance > 0 ? (float)speed / (float)distance : 0.0f;
    vx = (short)(dx * scale);
    vy = (short)(dy * scale);
    vz = (short)(dz * scale);
    if (distance < 512 && x == f_x && y == f_y && z == f_z)
    {
        fate_adjust_status_value(-50);                 /* point-blank */
        return;
    }
    sx = x0 + (vx >> 1);
    sy = y0 + (vy >> 1);
    sect = src->sectnum;
    updatesector(sx, sy, &sect);
    if (sect < 0) return;

    switch (type)
    {
        case 0: fate_sound(64, x0, y0, 0); repeat = 8;  tile = 0x2fe; ang = src->ang; owner = 2; tag = 0x100; break;
        case 1: fate_sound(46, x0, y0, 0); repeat = 6;  tile = 0x30b; ang = 0;        owner = 2; tag = 0xa00; break;
        case 2: fate_sound(27, x0, y0, 0); repeat = 8;  tile = 0x311; ang = src->ang; owner = 2; tag = 0x100; break;
        case 3: fate_sound(79, x0, y0, 0); repeat = 8;  tile = 0x366; ang = src->ang; owner = 2; tag = 0x3000; break;
        case 4: fate_sound(155, x0, y0, 0); repeat = 8; tile = 0x30e; ang = 0;        owner = 2; tag = 0x100; break;
        case 5: fate_sound(162, x0, y0, 0); repeat = 18; tile = 0x366; ang = 0;       owner = actor_sprite; tag = 0x4200; break;
        default: return;
    }
    if (f_projectile_count >= 511) { puts("FATE: projectile list overflow"); return; }
    n = (short)insertsprite(sect, 0);
    if (n < 0) return;
    sprite[n].x = sx; sprite[n].y = sy;
    sprite[n].z = (long)((unsigned long)z0 + (unsigned long)(long)(vz >> 1));
    sprite[n].cstat = 128; sprite[n].shade = -64; sprite[n].pal = 0; sprite[n].clipdist = 0;
    sprite[n].xrepeat = (unsigned char)repeat; sprite[n].yrepeat = (unsigned char)repeat;
    sprite[n].xoffset = 0; sprite[n].yoffset = 0;
    sprite[n].picnum = (short)tile; sprite[n].ang = (short)ang; sprite[n].owner = (short)owner;
    sprite[n].lotag = (short)tag; sprite[n].hitag = 0; sprite[n].extra = 0;
    sprite[n].xvel = vx; sprite[n].yvel = vy; sprite[n].zvel = vz;
    f_projectile_list[f_projectile_count++] = n;
}

/* ------------------------------------------------------------------------ */
/*  Damage: projectile_hit.c apply_projectile_hit()                          */
/* ------------------------------------------------------------------------ */
/* Fate-RE's recovered projectile_hit.c and sprite_blast.c both double the
 * actor sprite's xrepeat when it dies.  The corresponding death ART frames
 * (2477..2486 and 2772..2781) are already deliberately laid out as prone,
 * wide images.  In NeuFate's Build renderer, applying the extra multiplier
 * makes those frames excessively stretched.  Keep the original operation
 * available for strict DOS comparison, but default it off for the port.
 * Define FATE_DOS_WIDEN_ACTOR_CORPSES=1 to restore the recovered DOS scaling.
 */
#ifndef FATE_DOS_WIDEN_ACTOR_CORPSES
#define FATE_DOS_WIDEN_ACTOR_CORPSES 0
#endif
static void fate_actor_adjust_corpse_width(spritetype *sp)
{
#if FATE_DOS_WIDEN_ACTOR_CORPSES
    sp->xrepeat = (unsigned char)(sp->xrepeat * 2);
#else
    (void)sp;
#endif
}

static void fate_actor_kill_now(int a)
{
    FateActor *A = &f_act[a];
    spritetype *sp = &sprite[A->sprite];
    sp->z = sector[sp->sectnum].floorz;
    sp->cstat = 0;
    A->kind = 3;
}

/* Returns 1 when the target is an actor (so the caller must not run the
 * generic sprite-sequence handling for it). */
static int fate_apply_projectile_hit(short target, short projectile)
{
    int a, damage = 0, tag;
    FateActor *A;
    if (target < 0 || target >= MAXSPRITES) return 0;
    a = f_sprmap[target];
    if (a < 0) return 0;
    A = &f_act[a];
    /* The original disables collision on the first fatal hit. Keep the death
     * transition idempotent as well: a later splash or stale hit must not
     * double the already widened corpse a second time. */
    if (A->kind == 3 || A->health <= 0) return 1;
    tag = sprite[projectile].lotag & 0xffff;
    if (tag == 0x100) damage = -200;
    else if (tag == 0xa00) damage = -125;
    else if (tag == 0x3000) damage = -300;
    else if (tag == 0x4200) damage = -25;
    A->health = (short)(A->health + damage);
    if (A->health <= 0)
    {
        spritetype *sp = &sprite[target];
        sp->z = sector[sp->sectnum].floorz;
        sp->cstat = 0;
        fate_actor_adjust_corpse_width(sp);
        A->kind = 3;
        fate_start_sequence(target);                 /* death sequence */
    }
    else
        A->kind = (sprite[projectile].owner == 1) ? 5 : 4;
    return 1;
}

/* sprite_blast.c: actors inside a blast die outright. [ASSUMED] The recovered
 * C only shows the actor lookup; the kill mirrors the death path above. */
static void fate_actor_blast_kill(short s)
{
    int a;
    if (s < 0 || s >= MAXSPRITES) return;
    a = f_sprmap[s];
    if (a < 0 || f_act[a].kind == 3) return;
    f_act[a].health = 0;
    fate_actor_kill_now(a);
    fate_actor_adjust_corpse_width(&sprite[s]);
}

/* Enemy missiles hit the player when they get close. The original gives the
 * player a sprite for the engine to collide with; the port has none. */
static int fate_actor_projectile_hits_player(short n)
{
    long dx = sprite[n].x - f_x, dy = sprite[n].y - f_y, dz = sprite[n].z - f_z;
    int tag, damage = 0;
    if (sprite[n].owner == 1) return 0;               /* the player's own */
    if (fate_abs_l(dx) > 160 || fate_abs_l(dy) > 160 || fate_abs_l(dz) > 6000) return 0;
    tag = sprite[n].lotag & 0xffff;
    if (tag == 0x100) damage = -200;
    else if (tag == 0xa00) damage = -125;
    else if (tag == 0x3000) damage = -300;
    else if (tag == 0x4200) damage = -25;
    fate_adjust_status_value((short)damage);
    return 1;
}

/* ------------------------------------------------------------------------ */
/*  actor_common.c update_actor_common()                                     */
/* ------------------------------------------------------------------------ */
static void fate_actor_common(int a)
{
    FateActor *A = &f_act[a];
    spritetype *sp = &sprite[A->sprite];
    unsigned short tile;
    int sound;

    if (A->kind == 3) return;
    if (A->recovery != 0 && f_adv_clock)
    {
        ++A->recovery;
        if (A->recovery > 6) A->recovery = A->kind = 0;
    }
    if (A->health <= 0)
    {
        sp->z = sector[sp->sectnum].floorz;
        sp->cstat = 0;
        sp->clipdist = (unsigned char)(sp->clipdist + sp->clipdist);   /* offset 18 */
        A->kind = 3;
        fate_start_sequence(A->sprite);
        return;
    }
    if (f_alt_fire)
    {
        long dx = FA_UDIFF(sp->x, f_x), dy = FA_UDIFF(sp->y, f_y);
        if (ksqrt((long)(FA_SQ(dx) + FA_SQ(dy))) < 350)
        {
            int delta = fate_abs_l(getangle(dx, dy) - f_ang);
            if (delta > 1024) delta = 2047 - delta;
            if (delta < 120)
            {
                if ((f_selected_weapon & 7) != 0)               /* real weapon */
                { A->kind = 4; A->health -= 300; }
                else if ((fate_rand() & 3) == 3 || A->mode == 2)
                { A->kind = 5; A->health = (short)(A->health - 200); }
            }
        }
    }
    if (A->kind != 4 && A->kind != 5) return;
    if (A->recovery != 0) return;
    tile = (unsigned short)A->tiles[0];
    sound = -1;
    if (tile == 0x966)      sound = fate_rand() % 4 + 0x24;
    else if (tile == 0x9b8) sound = fate_rand() % 2 + 0x3a;
    else if (tile == 0xa02) sound = fate_rand() % 2 + 0x57;
    else if (tile == 0xa70) sound = fate_rand() % 2 + 0x49;
    if (sound >= 0) fate_sound(sound, sp->x, sp->y, 0);
    A->recovery = 3;
}

/* ------------------------------------------------------------------------ */
/*  Attack routines                                                          */
/* ------------------------------------------------------------------------ */
#define FA_FRAME (sprite[slot].picnum)
#define FA_ELAPSED FA_UDIFF(totalclock, A->last_clock)

static void fate_actor_pos_clip(FateActor *A, long vx, long vy)
{
    spritetype *sp = &sprite[A->sprite];
    long x = sp->x, y = sp->y, z = sp->z;
    short dest = sp->sectnum;
    clipmove(&x, &y, &z, &dest, vx, vy, (long)sp->clipdist << 2, 7296, 3648, FATE_CLIP);
    if (fate_actor_can_step(sp, dest)) fate_actor_place(A, x, y, dest);
}

/* profile one, mode one: close-range fighter */
static void fate_actor_melee_p1(int a, short base)
{
    FateActor *A = &f_act[a];
    short slot = A->sprite, tile, roll;
    spritetype *sp = &sprite[slot];
    long dx, dy;
    int angle;

    if (A->kind == 3) return;
    if (FA_FRAME == base + 64) { if (A->kind != 0) return; FA_FRAME = base + 55; }
    if (A->kind == 4 || A->kind == 5)
    {
        if (f_defer_mode) A->recovery = A->kind = 0;
        else
        {
            roll = fate_rand() & 3;
            if (roll < 3 || A->kind == 4)
            { FA_FRAME = base + 64; fate_sound(36 + fate_rand() % 4, sp->x, sp->y, 0); return; }
            FA_FRAME = base + 65;
            A->kind = 0;
            fate_sound(36 + fate_rand() % 4, sp->x, sp->y, 0);
        }
    }
    dx = FA_UDIFF(sp->x, f_x);
    dy = FA_UDIFF(sp->y, f_y);
    f_target_distance = ksqrt((long)(FA_SQ(dx) + FA_SQ(dy)));
    angle = fate_abs_l(getangle(dx, dy) - f_ang);
    if (angle > 1024) angle = 2047 - angle;
    tile = FA_FRAME;
    if (tile >= base + 69 && tile <= base + 70)
    {
        if ((FA_ELAPSED > 200 || f_force_attack) && tile == base + 70) { FA_FRAME = base + 55; return; }
        if (FA_ELAPSED > 60 && f_horiz == 100)
        {
            if (tile != base + 70)
            {
                FA_FRAME = base + 70;
                A->last_clock = FA_UDIFF(totalclock, 61);
                f_entry_hit_x = (long)(-(unsigned long)dx << 13);
                f_entry_hit_y = (long)(-(unsigned long)dy << 13);
                fate_adjust_status_value(-100);
                fate_sound(15 + fate_rand() % 2, 0, 0, 0);
            }
        }
        else if (f_horiz > 100)
        { if (f_horiz - 100 <= FATE_TPS * 4) f_horiz = 100; else f_horiz -= FATE_TPS * 3; }
        else if (f_horiz < 100)
        { if (100 - f_horiz <= FATE_TPS * 4) f_horiz = 100; else f_horiz += FATE_TPS * 3; }
        return;
    }
    if (tile >= base + 65 && tile <= base + 68)
    {
        if (tile == base + 67)
        {
            if (FA_ELAPSED > 20)
            { A->last_clock = totalclock; ++FA_FRAME; if (FA_FRAME > base + 68) FA_FRAME = base + 55; }
        }
        else if (FA_ELAPSED > 10)
        { A->last_clock = totalclock; ++FA_FRAME; if (FA_FRAME > base + 68) FA_FRAME = base + 55; }
        fate_actor_pos_clip(A, (long)((unsigned long)dx * FATE_TPS << 10), (long)((unsigned long)dy * FATE_TPS << 10));
        return;
    }
    if (tile >= base + 59 && tile <= base + 60)
    {
        if (FA_ELAPSED > 10)
        { A->last_clock = totalclock; ++FA_FRAME; if (FA_FRAME > base + 60) FA_FRAME = base + 55; }
        return;
    }
    if (tile >= base + 61 && tile <= base + 63)
    {
        if (FA_ELAPSED > 10)
        { A->last_clock = totalclock; ++FA_FRAME; if (FA_FRAME > base + 63) FA_FRAME = base + 55; }
        return;
    }
    if (A->action > 0) FA_FRAME = base + 55;
    else
    {
        FA_FRAME = base + 35;
        if ((long)((unsigned long)f_target_distance + A->frame_counter) >= 850)
        { A->frame_counter = 200; A->seq_init = 16; }
        else
        {
            A->frame_counter = -200; A->seq_init = 4;
            if ((long)((unsigned long)f_target_distance + A->frame_counter) <= 400) FA_FRAME = base + 55;
        }
    }
    if (f_adv_clock && A->action == 0 && f_target_distance <= 400)
    {
        roll = fate_rand() & 63;
        if (roll < 16) { A->action = ((roll & 1) == 1) ? 1 : 2; A->last_clock = totalclock; }
    }
    if (A->action > 0)
    {
        if (FA_ELAPSED < 50)
        {
            long sx = (long)((unsigned long)sintable[(sp->ang + 1024) & 2047] * FATE_TPS << 3);
            long sy = (long)((unsigned long)sintable[(sp->ang + 512) & 2047] * FATE_TPS << 3);
            if (A->action == 2) { sx = -sx; sy = -sy; }
            fate_actor_pos_clip(A, sx, sy);
        }
        else A->action = 0;
    }
    else if (f_target_distance > 285)
    {
        fate_actor_route(a, f_x, f_y, f_sect);
    }
    if (f_adv_clock && f_target_distance <= 285 && fate_abs_l(FA_UDIFF(sp->z, f_z)) < 5000)
    {
        roll = fate_rand() & 31;
        if (roll == 31)
        {
            if (angle < 60 && f_actor_hit_timer == 0)
            {
                f_defer_mode = 1;
                f_actor_hit_timer = -15;
                FA_FRAME = base + 69;
                f_entry_hit_x = 0;
                f_entry_hit_y = 0;
                A->last_clock = totalclock;
            }
        }
        else if (roll < 16)
        {
            A->action = 0;
            if ((fate_rand() & 1) == 0)
            {
                A->last_clock = totalclock; FA_FRAME = base + 59;
                fate_adjust_status_value(-50);
                fate_sound(23 + fate_rand() % 4, 0, 0, 0);
            }
            else
            {
                A->last_clock = totalclock; FA_FRAME = base + 61;
                fate_adjust_status_value(-50);
                fate_sound(23 + fate_rand() % 4, 0, 0, 0);
            }
        }
    }
}

/* profile two, mode one: close-range fighter (own frame layout, no grab) */
static void fate_actor_melee_p2(int a, short base)
{
    FateActor *A = &f_act[a];
    short slot = A->sprite, tile, roll;
    spritetype *sp = &sprite[slot];
    long dx, dy, distance;

    if (A->kind == 3) return;
    if (FA_FRAME == base + 59) { if (A->kind != 0) return; FA_FRAME = base + 50; }
    if (A->kind == 4 || A->kind == 5)
    {
        if (f_defer_mode) A->kind = A->recovery = 0;
        else
        {
            roll = fate_rand() & 3;
            if (roll < 3 || A->kind == 4)
            { FA_FRAME = base + 59; fate_sound(58 + fate_rand() % 2, sp->x, sp->y, 0); return; }
            FA_FRAME = base + 60;
            A->kind = 0;
            fate_sound(58 + fate_rand() % 2, sp->x, sp->y, 0);
        }
    }
    dx = FA_UDIFF(sp->x, f_x);
    dy = FA_UDIFF(sp->y, f_y);
    distance = ksqrt((long)(FA_SQ(dx) + FA_SQ(dy)));
    tile = FA_FRAME;
    if (tile >= base + 60 && tile <= base + 63)
    {
        if (tile == base + 61)
        {
            if (FA_ELAPSED > 20)
            { A->last_clock = totalclock; ++FA_FRAME; if (FA_FRAME > base + 62) FA_FRAME = base + 50; }
        }
        else if (FA_ELAPSED > 10)
        { A->last_clock = totalclock; ++FA_FRAME; if (FA_FRAME > base + 62) FA_FRAME = base + 50; }
        fate_actor_pos_clip(A, (long)((unsigned long)dx * FATE_TPS << 10), (long)((unsigned long)dy * FATE_TPS << 10));
        return;
    }
    if (tile == base + 45)
    {
        if (FA_ELAPSED > 50) { FA_FRAME = base + 50; A->kind = 0; }
        return;
    }
    if (tile >= base + 54 && tile <= base + 55)
    {
        if (FA_ELAPSED > 10)
        { A->last_clock = totalclock; ++FA_FRAME; if (FA_FRAME > base + 55) FA_FRAME = base + 50; }
        return;
    }
    if (tile >= base + 56 && tile <= base + 58)
    {
        if (FA_ELAPSED > 10)
        { A->last_clock = totalclock; ++FA_FRAME; if (FA_FRAME > base + 58) FA_FRAME = base + 50; }
        return;
    }
    if (A->action > 0) FA_FRAME = base + 50;
    else
    {
        FA_FRAME = base + 5;
        if ((long)((unsigned long)distance + A->frame_counter) >= 850)
        { A->frame_counter = 200; A->seq_init = 8; }
        else
        {
            A->frame_counter = -200; A->seq_init = 4;
            if ((long)((unsigned long)distance + A->frame_counter) <= 400) FA_FRAME = base + 50;
        }
    }
    if (f_adv_clock && A->action == 0 && distance <= 400)
    {
        roll = fate_rand() & 63;
        if (roll < 16) { A->action = ((roll & 1) == 1) ? 1 : 2; A->last_clock = totalclock; }
    }
    if (A->action > 0)
    {
        if (FA_ELAPSED < 50)
        {
            long sx = (long)((unsigned long)sintable[(sp->ang + 1024) & 2047] * FATE_TPS << 3);
            long sy = (long)((unsigned long)sintable[(sp->ang + 512) & 2047] * FATE_TPS << 3);
            if (A->action == 2) { sx = -sx; sy = -sy; }
            fate_actor_pos_clip(A, sx, sy);
        }
        else A->action = 0;
    }
    else if (distance > 285)
        fate_actor_route(a, f_x, f_y, f_sect);
    if (f_adv_clock && distance <= 285 && fate_abs_l(FA_UDIFF(sp->z, f_z)) < 5000)
    {
        roll = fate_rand() & 31;
        if (roll < 16)
        {
            A->action = 0;
            if ((fate_rand() & 1) == 0)
            {
                FA_FRAME = base + 54; A->last_clock = totalclock;
                fate_adjust_status_value(-50);
                fate_sound(50 + fate_rand() % 3, sp->x, sp->y, 0);
            }
            else
            {
                FA_FRAME = base + 56; A->last_clock = totalclock;
                fate_adjust_status_value(-50);
                fate_sound(53 + fate_rand() % 3, sp->x, sp->y, 0);
            }
        }
    }
}

/* SAMPLE(shift) from the recovered C: random offset snapped by the 0xf880 mask */
static short fate_actor_sample(int shift)
{
    return (short)(((short)((unsigned long)fate_rand() * 2UL) >> shift) & 0xf880);
}

/* the mode-two retarget search shared by both profiles: pick a spot near
 * the goal the actor can see the player from */
static void fate_actor_height_place(FateActor *A, short base, int p2)
{
    spritetype *sp = &sprite[A->sprite];
    long h = (long)sp->yrepeat * tilesizy[sp->picnum] * 2;
    (void)base; (void)p2;
    sp->z = FA_FLOOR(sp->sectnum) - h;
}

/* profile one, mode two: ranged attacker */
static void fate_actor_ranged_p1(int a, short target, long tx, long ty, long tz, short tsect, short base)
{
    FateActor *A = &f_act[a];
    short slot = A->sprite, visible = 0, retarget = 0, attempt, dest;
    spritetype *sp = &sprite[slot];
    long x, y, z, cz, ch, fz, fh;

    (void)target;
    if (A->kind == 3) return;
    if (A->kind == 4 || A->kind == 5)
    {
        FA_FRAME = base + 95;
        A->tgt_x = sp->x; A->tgt_y = sp->y; A->tgt_sector = sp->sectnum;
        return;
    }
    if (FA_FRAME >= base + 60 && FA_FRAME <= base + 70)
    {
        if (f_adv_clock) { FA_FRAME += 5; if (FA_FRAME > base + 70) FA_FRAME = base + 55; }
        return;
    }
    if (FA_FRAME >= base + 80 && FA_FRAME <= base + 90)
    {
        if (f_adv_clock) { FA_FRAME += 5; if (FA_FRAME > base + 90) FA_FRAME = base + 75; }
        return;
    }
    if (!A->kind)
    {
        if (f_adv_clock)
        {
            visible = (short)cansee(sp->x, sp->y, sp->z, sp->sectnum, tx, ty, tz, tsect);
            if (((fate_rand() & 15) == 7 && A->has_fired == 1) || visible != 1) retarget = 1;
            else if (A->tgt_sector == -1) retarget = 1;
            else retarget = 0;
            if (FA_FRAME == base + 55 && (fate_rand() & 255) < 80 && visible == 1)
            {
                FA_FRAME = base + 60;
                fate_actor_fire(slot, tx, ty, tz, 512, A->projectile);
                A->recovery = 1; A->has_fired = 1;
            }
            if (FA_FRAME == base + 75 && (fate_rand() & 255) < 80 && visible == 1)
            {
                FA_FRAME = base + 80;
                fate_actor_fire(slot, tx, ty, tz, 512, A->projectile);
                A->recovery = 1; A->has_fired = 1;
            }
        }
    }
    else
    {
        z = FA_FLOOR(A->tgt_sector < 0 ? sp->sectnum : A->tgt_sector) - 3000;
        if ((short)cansee(A->tgt_x, A->tgt_y, z, A->tgt_sector, tx, ty, tz, tsect) == 1)
        {
            short sc = sp->cstat;
            sp->cstat &= ~1;
            getzrange(A->tgt_x, A->tgt_y, z, A->tgt_sector, &cz, &ch, &fz, &fh, (long)sp->clipdist * 4, FATE_CLIP);
            sp->cstat = sc;
            retarget = ((unsigned long)fh >= 0xc000UL) ? 1 : 0;
        }
        else retarget = 1;
    }
    if (retarget == 1)
    {
        for (attempt = 0; attempt <= 1; attempt++)
        {
            short dx = fate_actor_sample(3), dy = fate_actor_sample(4);
            if (dx == 0 && dy == 0) continue;
            x = tx + dx; y = ty + dy;
            dest = sp->sectnum;
            updatesector(x, y, &dest);
            if (dest < 0 || (sector[dest].hitag & 0x8000)) continue;
            z = FA_FLOOR(dest) - 3000;
            if ((short)cansee(x, y, z, dest, tx, ty, tz, tsect) == 1)
            {
                A->has_fired = 0; A->tgt_x = x; A->tgt_y = y; A->tgt_sector = dest;
                break;
            }
        }
    }
    if (A->tgt_sector != -1 && A->kind != 4 && A->kind != 5)
    {
        fate_move_actor(a, A->tgt_x, A->tgt_y, A->tgt_sector, tx, ty);
        if (A->kind == 1) FA_FRAME = base + 35;
    }
    if (!A->recovery)
    {
        if (!A->kind)
        {
            if (FA_FRAME != base + 55 && FA_FRAME != base + 75)
            {
                FA_FRAME = ((fate_rand() & 255) > 127) ? base + 55 : base + 75;
                fate_actor_height_place(A, base, 1);
            }
        }
        else if (A->kind == 1) FA_FRAME = base + 35;
        else if (FA_FRAME != base + 75)
        {
            FA_FRAME = base; A->recovery = 1;
            fate_actor_height_place(A, base, 1);
        }
    }
}

/* profile two, mode two: ranged attacker (keeps its distance; shots fire on
 * a wind-up animation rather than instantly) */
static void fate_actor_ranged_p2(int a, short target, long tx, long ty, long tz, short tsect, short base)
{
    FateActor *A = &f_act[a];
    short slot = A->sprite, visible = 0, retarget = 0, attempt, dest;
    spritetype *sp = &sprite[slot];
    long x, y, z, cz, ch, fz, fh;

    (void)target;
    if (A->kind == 3) return;
    if (A->kind == 4 || A->kind == 5)
    {
        FA_FRAME = base + 59;
        A->tgt_x = sp->x; A->tgt_y = sp->y; A->tgt_sector = sp->sectnum;
        return;
    }
    if (FA_FRAME >= base + 30 && FA_FRAME <= base + 40)
    {
        if (f_adv_clock)
        {
            FA_FRAME += 5;
            if (FA_FRAME == base + 40)
            {
                fate_actor_fire(slot, tx, ty, tz, 512, A->projectile);
                A->has_fired = 1;
            }
            if (FA_FRAME > base + 40) FA_FRAME = base + 25;
        }
        return;
    }
    if (!A->kind)
    {
        if (f_adv_clock)
        {
            visible = (short)cansee(sp->x, sp->y, sp->z, sp->sectnum, tx, ty, tz, tsect);
            if (((fate_rand() & 15) == 7 && A->has_fired == 1) || visible != 1) retarget = 1;
            else if (A->tgt_sector == -1) retarget = 1;
            else retarget = 0;
            if (FA_FRAME == base + 25 && (fate_rand() & 255) < 80 && visible == 1)
            { FA_FRAME = base + 30; A->recovery = 1; }
        }
    }
    else
    {
        z = FA_FLOOR(A->tgt_sector < 0 ? sp->sectnum : A->tgt_sector) - 3000;
        if ((short)cansee(A->tgt_x, A->tgt_y, z, A->tgt_sector, tx, ty, tz, tsect) == 1)
        {
            short sc = sp->cstat;
            sp->cstat &= ~1;
            getzrange(A->tgt_x, A->tgt_y, z, A->tgt_sector, &cz, &ch, &fz, &fh, (long)sp->clipdist * 2, FATE_CLIP);
            sp->cstat = sc;
            if ((unsigned long)fh < 0xc000UL || (unsigned long)fh - 0xc000UL == (unsigned long)slot) retarget = 0;
            else retarget = 1;
        }
        else retarget = 1;
    }
    if (retarget == 1)
    {
        for (attempt = 0; attempt <= 1; attempt++)
        {
            short dx = fate_actor_sample(3), dy = fate_actor_sample(3);
            long cur, cand;
            if (dx == 0 && dy == 0) continue;
            x = sp->x + dx; y = sp->y + dy;
            dest = sp->sectnum;
            updatesector(x, y, &dest);
            if (dest < 0 || (sector[dest].hitag & 0x8000)) continue;
            cur = ksqrt((long)(FA_SQ(FA_UDIFF(sp->x, f_x)) + FA_SQ(FA_UDIFF(sp->y, f_y))));
            cand = ksqrt((long)(FA_SQ(FA_UDIFF(x, f_x)) + FA_SQ(FA_UDIFF(y, f_y))));
            if (cand > cur) continue;                  /* never farther than now */
            A->has_fired = 0; A->tgt_x = x; A->tgt_y = y; A->tgt_sector = dest;
            break;
        }
    }
    if (A->tgt_sector != -1 && A->kind != 4 && A->kind != 5)
    {
        fate_move_actor(a, A->tgt_x, A->tgt_y, A->tgt_sector, tx, ty);
        if (A->kind == 1) FA_FRAME = base + 5;
    }
    if (!A->recovery)
    {
        if (A->kind == 0)
        {
            if (FA_FRAME != base + 25) { FA_FRAME = base + 25; fate_actor_height_place(A, base, 2); }
        }
        else if (A->kind == 1) FA_FRAME = base + 5;
        else if (FA_FRAME != base)
        { A->recovery = 1; FA_FRAME = base; fate_actor_height_place(A, base, 2); }
    }
}

/* ------------------------------------------------------------------------ */
/*  Patrol wrappers: actor_profile_*_mode_three..six.asm                     */
/*  3/6 follow a waypoint list, 4/5 walk to a stored destination;            */
/*  3/4 engage with the ranged routine, 5/6 with the melee routine.          */
/* ------------------------------------------------------------------------ */
static void fate_actor_engage_call(int a, int ranged)
{
    FateActor *A = &f_act[a];
    short sector_ = f_sect;
    if (ranged)
    {
        if (A->profile == 1) fate_actor_ranged_p1(a, 0, f_x, f_y, f_z, sector_, A->tiles[2]);
        else                 fate_actor_ranged_p2(a, 0, f_x, f_y, f_z, sector_, A->tiles[2]);
    }
    else
    {
        if (A->profile == 1) fate_actor_melee_p1(a, A->tiles[1]);
        else                 fate_actor_melee_p2(a, A->tiles[1]);
    }
}

static void fate_actor_wrapper(int a, int waypoint_patrol, int ranged)
{
    FateActor *A = &f_act[a];
    short slot = A->sprite;
    spritetype *sp = &sprite[slot];
    short base = A->tiles[A->mode];       /* DISPATCH_TILE(mode, ...) */
    int reaction, cs;

    if (A->engaged == 1)
    {
        A->seq_init = (A->profile == 1) ? 0x10 : 0x08;
        fate_actor_engage_call(a, ranged);
        if ((short)cansee(sp->x, sp->y, sp->z, sp->sectnum, f_x, f_y, f_z, f_sect) == 1)
            A->vis_timer = 30;
        else if (f_adv_clock && A->vis_timer) --A->vis_timer;
        if (A->vis_timer == 0) A->engaged = 0;
        return;
    }

    A->seq_init = (A->profile == 1) ? 6 : 8;
    if (A->kind == 3) return;
    /* frame held while hurt: the asm's "add edx, N" differs by profile/mode */
    if (A->profile == 1) reaction = ranged ? 0x5f : 0x40;
    else if (waypoint_patrol) reaction = ranged ? 0x3b : 0x5f;
    else reaction = ranged ? 0x2d : 0x5f;
    if (A->kind == 4 || A->kind == 5)
    {
        sp->picnum = (short)(base + reaction);
        goto check_player_action;
    }
    /* waypoint patrols (3, 6) always show base+5; destination patrols (4, 5)
     * show base while kind is 0 and base+5 otherwise */
    sp->picnum = (short)(waypoint_patrol ? base + 5 : (A->kind == 0 ? base : base + 5));

    if (waypoint_patrol)
    {
        {
            int guard;
            if (A->wp_next < 0 || A->wp_next >= FATE_NUM_WAYPOINTS) A->wp_next = A->wp_first;
            for (guard = 0; guard < 3; guard++)      /* a list ends at x == -1 */
            {
                long wx = fate_waypoints[A->wp_next][0];
                if (wx != -1) break;
                A->wp_next = A->wp_first;
            }
            A->tgt_x = fate_waypoints[A->wp_next][0];
            A->tgt_y = fate_waypoints[A->wp_next][1];
        }
        {
            short sc = sp->sectnum;
            updatesector(A->tgt_x, A->tgt_y, &sc);
            A->tgt_sector = sc;
        }
        if (A->tgt_sector != -1 && A->kind != 4)
        {
            fate_move_actor(a, A->tgt_x, A->tgt_y, 0, 0, 0);
            if (A->kind == 0) ++A->wp_next;
        }
    }
    else
    {
        A->tgt_x = A->dest_x; A->tgt_y = A->dest_y;
        {
            short sc = sp->sectnum;
            updatesector(A->tgt_x, A->tgt_y, &sc);
            A->tgt_sector = sc;
        }
        if (A->tgt_sector != -1 && A->kind != 4)
            fate_move_actor(a, A->tgt_x, A->tgt_y, 0, A->turn_x, A->turn_y);
    }

    /* sight: inside a 682-unit cone and visible -> engage */
    {
        int vis = cansee(sp->x, sp->y, sp->z, sp->sectnum, f_x, f_y, f_z, f_sect);
        long ang = fate_abs_l((getangle(f_x - sp->x, f_y - sp->y) - sp->ang) & 2047);
        if (ang > 1024) ang = 2048 - ang;
        if (ang <= 682 && vis == 1)
        {
            A->engaged = 1; A->vis_timer = 30;
            fate_actor_sight_sound(A);
            A->kind = 2;
        }
    }
check_player_action:
    cs = f_player_action;
    if (cs == 1 || cs == 2)
    {
        long lim = (cs == 1) ? 3000 : 4000;
        if (fate_abs_l(f_x - sp->x) <= lim && fate_abs_l(f_y - sp->y) <= lim)
        {
            A->engaged = 1; A->vis_timer = 30;
            fate_actor_sight_sound(A);
            A->kind = 0;
        }
    }
}

/* ------------------------------------------------------------------------ */
/*  actor_dispatch.c                                                         */
/* ------------------------------------------------------------------------ */
static void fate_actor_dispatch(int a)
{
    FateActor *A = &f_act[a];
    spritetype *sp;
    unsigned char mode;

    if (A->kind == 3) return;
    mode = A->mode;
    if (mode != A->prev_mode)
    {
        if (f_defer_mode == 0)
        {
            sp = &sprite[A->sprite];
            A->prev_mode = mode;
            A->kind = 2;
            A->engaged = 0; A->has_fired = 0; A->recovery = 0;
            if (mode != 0)
            {
                A->tgt_x = sp->x; A->tgt_y = sp->y; A->tgt_sector = sp->sectnum;
                sp->picnum = A->tiles[mode];
            }
        }
        else mode = A->prev_mode;
    }
    if (A->profile < 1 || A->profile > 2 || mode == 0) return;
    switch (mode)
    {
        case 1:
            fate_actor_common(a);
            if (A->profile == 1) fate_actor_melee_p1(a, A->tiles[1]);
            else                 fate_actor_melee_p2(a, A->tiles[1]);
            break;
        case 2:
            A->seq_init = (A->profile == 1) ? 0x10 : 0x08;
            fate_actor_common(a);
            if (A->profile == 1) fate_actor_ranged_p1(a, 0, f_x, f_y, f_z, f_sect, A->tiles[2]);
            else                 fate_actor_ranged_p2(a, 0, f_x, f_y, f_z, f_sect, A->tiles[2]);
            break;
        case 3: fate_actor_common(a); fate_actor_wrapper(a, 1, 1); break;
        case 4: fate_actor_common(a); fate_actor_wrapper(a, 0, 1); break;
        case 5: fate_actor_common(a); fate_actor_wrapper(a, 0, 0); break;
        case 6:
            if (A->profile == 1) { fate_actor_common(a); fate_actor_wrapper(a, 1, 0); }
            break;                      /* profile two has no mode six */
        default: break;
    }
}

/* ------------------------------------------------------------------------ */
/*  Board load (restore_board_actor_sprites.c) and per-frame update          */
/* ------------------------------------------------------------------------ */
static void fate_actor_save_board(int board)
{
    int i, slot, old_sprite;
    if (board < 0 || board >= 26) return;
    memset(f_saved_actor_valid[board], 0, sizeof(f_saved_actor_valid[board]));
    memset(f_saved_actor_sprite_valid[board], 0,
           sizeof(f_saved_actor_sprite_valid[board]));

    /* Actor definitions identify the slots belonging to this board. Save the
     * complete runtime record, not just position/health: Fate-RE retains mode,
     * target, waypoint, recovery and sequence state in its global actor bank. */
    for (i = 0; i < FATE_NUM_ACTOR_DEFS; ++i)
    {
        const FateActorDef *d = &fate_actor_defs[i];
        FateActor *A;
        if (d->board != board) continue;
        slot = d->slot;
        if (slot < 0 || slot >= FATE_ACTOR_SLOTS) continue;
        A = &f_act[slot];
        f_saved_actors[board][slot] = *A;
        f_saved_actor_valid[board][slot] = 1;
        old_sprite = A->sprite;
        if (old_sprite >= 0 && old_sprite < MAXSPRITES &&
            f_sprmap[old_sprite] == slot &&
            sprite[old_sprite].statnum < MAXSTATUS &&
            sprite[old_sprite].sectnum >= 0 && sprite[old_sprite].sectnum < numsectors)
        {
            f_saved_actor_sprites[board][slot] = sprite[old_sprite];
            f_saved_actor_sprite_valid[board][slot] = 1;
            deletesprite((short)old_sprite);
            f_sprmap[old_sprite] = -1;
        }
        A->sprite = -1;
    }
}

static void fate_actor_load_board(int board)
{
    int i, t;
    memset(f_act, 0, sizeof(f_act));
    f_act_count = 0;
    f_adv_last = totalclock;
    f_player_action = 0; f_alt_fire = 0; f_defer_mode = 0; f_force_attack = 0;
    f_actor_hit_timer = 0;
    for (i = 0; i < FATE_NUM_ACTOR_DEFS; i++)
    {
        const FateActorDef *d = &fate_actor_defs[i];
        FateActor *A;
        spritetype *sp;
        short sect, n, tile;
        if (d->board != board) continue;
        if (d->slot + 1 > f_act_count) f_act_count = (short)(d->slot + 1);
        A = &f_act[d->slot];

        /* A board visited earlier restores its saved actor record and sprite
         * at the exact sector/position/frame it had when the player left.
         * Actors whose death animation had already removed their sprite stay
         * dead; they are not respawned from the static definition. */
        if (f_saved_actor_valid[board][d->slot])
        {
            *A = f_saved_actors[board][d->slot];
            A->board = (unsigned char)board;
            A->sprite = -1;
            if (!A->active || !f_saved_actor_sprite_valid[board][d->slot])
            {
                A->active = 0;
                continue;
            }
            sp = &f_saved_actor_sprites[board][d->slot];
            sect = sp->sectnum;
            if (sect < 0 || sect >= numsectors || sp->statnum < 0 || sp->statnum >= MAXSTATUS)
            {
                A->active = 0;
                continue;
            }
            n = (short)insertsprite(sect, sp->statnum);
            if (n < 0)
            {
                A->active = 0;
                continue;
            }
            sprite[n] = *sp;
            /* insertsprite built the linked-list membership; these fields
             * must agree with the lists it just updated. */
            sprite[n].sectnum = sect;
            sprite[n].statnum = sp->statnum;
            A->sprite = n;
            f_sprmap[n] = (short)d->slot;
            continue;
        }

        /* First visit: construct the actor from the recovered static board
         * definition, exactly as the previous NeuFate loader did. */
        A->sprite = -1;
        A->board = (unsigned char)d->board; A->profile = (unsigned char)d->profile;
        A->mode = A->prev_mode = (unsigned char)d->mode;
        A->template_number = (unsigned char)d->template_number;
        A->health = d->health; A->lotag = d->lotag; A->projectile = (unsigned char)d->projectile;
        A->seq_init = (unsigned char)d->sequence_initial;
        A->wp_first = A->wp_next = d->waypoint_first;
        A->z_offset = d->z_offset;
        A->dest_x = d->dest_x; A->dest_y = d->dest_y;
        A->turn_x = d->dest_p1; A->turn_y = d->dest_p2;
        for (t = 0; t < 7; t++) A->tiles[t] = d->tiles[t];
        A->tgt_sector = -1;
        sect = -1;
        updatesector(d->x, d->y, &sect);
        if (sect < 0)
        {
            printf("FATE: actor %d placed outside any sector, skipped\n", d->slot);
            continue;
        }
        tile = A->tiles[A->mode];
        n = (short)insertsprite(sect, 0);
        if (n < 0) continue;
        sp = &sprite[n];
        sp->x = d->x; sp->y = d->y;
        sp->cstat = 0x181;
        sp->picnum = tile;
        sp->shade = fate_actor_templates[A->template_number].shade;
        sp->pal = 0;
        sp->clipdist = (unsigned char)fate_actor_templates[A->template_number].clipdist;
        sp->xrepeat = (unsigned char)fate_actor_templates[A->template_number].xrepeat;
        sp->yrepeat = (unsigned char)fate_actor_templates[A->template_number].yrepeat;
        sp->xoffset = sp->yoffset = 0;
        sp->ang = 0x320;
        sp->owner = -1;
        sp->xvel = sp->yvel = sp->zvel = 0;
        sp->lotag = d->lotag; sp->hitag = 0; sp->extra = 0;
        sp->z = (long)((unsigned long)sector[sect].floorz + d->z_offset -
                       (unsigned long)sp->yrepeat * tilesizy[tile] * 2);
        A->sprite = n;
        A->active = 1;
        f_sprmap[n] = (short)d->slot;
    }
}


/* gameplay_update.c proximity trigger: registered doors are also activated
 * while any actor assigned to this board is near their original centre. */
static int fate_actor_near_position(long x, long y, int board)
{
    int i;
    for (i = 0; i < f_act_count; ++i)
    {
        FateActor *A = &f_act[i];
        spritetype *sp;
        long dx, dy;
        if (!A->active || A->board != board || A->sprite < 0 ||
            A->sprite >= MAXSPRITES) continue;
        sp = &sprite[A->sprite];
        if (sp->statnum >= MAXSTATUS) continue;
        dx = sp->x - x;
        dy = sp->y - y;
        if (dx < 0) dx = -dx;
        if (dy < 0) dy = -dy;
        if (dx < 1500 && dy < 1500) return 1;
    }
    return 0;
}

/* gameplay_update.c sets advance_clock once per frame, before anything runs:
 * true every 15 clock ticks.  The actor logic and the wall emitters share it. */
static void fate_advance_clock_update(void)
{
    if (totalclock - f_adv_last >= 15) { f_adv_clock = 1; f_adv_last = totalclock; }
    else f_adv_clock = 0;
}

static void fate_actor_update(void)
{
    int a;
    for (a = 0; a < f_act_count; a++)
        if (f_act[a].active && f_act[a].sprite >= 0)
            fate_actor_dispatch(a);
    if (f_actor_hit_timer < 0) ++f_actor_hit_timer;     /* [ASSUMED] decay */
    f_defer_mode = 0;
    f_alt_fire = 0;
    f_player_action = 0;
}
