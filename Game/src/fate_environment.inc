/* fate_environment.inc -- per-board environment features, textually included
 * by fate.c after fate_actor.inc.
 *
 * Ported from Fate-RE:
 *   board_loader.c            initialize_destination(): registers the lists
 *   proximity_sprites.c       update_proximity_sprites(): wall turrets
 *   board_environment_panning.c   floor / wall / sprite panning updates
 *
 * Activation sprites (tiles 934..937) are the wall-mounted fire emitters.
 * START has one (sprite 112, tile 935, past the first crushers), POWER2 has
 * sixteen (tiles 936/937) and BASMENT five.  Every board load rebuilds the
 * lists, exactly as initialize_destination() does. */

#define FATE_MAXACTSPR 64

static short         f_actspr[FATE_MAXACTSPR + 1];       /* 1-based list      */
static unsigned char f_actspr_counter[FATE_MAXACTSPR + 1];
static short         f_actspr_count;

static short f_pan_floor_sectors[1024];     static short f_pan_floor_count;
static short f_pan_wall_sectors[1024];      static short f_pan_wall_sector_count;
static short f_pan_walls[8192];             static short f_pan_wall_count;
static short f_pan_sprites[512];            static short f_pan_sprite_count;
static short f_pan_sectors[1024];           static short f_pan_sector_count;   /* tags 18..29 */

/* initialize_destination(): rebuild every environment list for this board */
static void fate_environment_load_board(void)
{
    int i;

    f_actspr_count = 0;
    f_pan_floor_count = f_pan_wall_sector_count = 0;
    f_pan_wall_count = f_pan_sprite_count = f_pan_sector_count = 0;

    for (i = 0; i < numsectors; i++)
    {
        if (sector[i].lotag == 4)  f_pan_floor_sectors[f_pan_floor_count++] = (short)i;
        if (sector[i].lotag == 11) f_pan_wall_sectors[f_pan_wall_sector_count++] = (short)i;
        if (sector[i].lotag >= 18 && sector[i].lotag <= 29) f_pan_sectors[f_pan_sector_count++] = (short)i;
    }
    for (i = 0; i < numwalls; i++)
        if (wall[i].lotag == 1) f_pan_walls[f_pan_wall_count++] = (short)i;

    for (i = 0; i < MAXSPRITES; i++)
    {
        if (sprite[i].statnum >= MAXSTATUS) continue;
        if (sprite[i].picnum >= 934 && sprite[i].picnum <= 937 &&
            f_actspr_count < FATE_MAXACTSPR)
        {
            ++f_actspr_count;
            f_actspr[f_actspr_count] = (short)i;
            f_actspr_counter[f_actspr_count] = 0;
        }
        if ((sprite[i].lotag & 255) == 3 && f_pan_sprite_count < 512)
            f_pan_sprites[f_pan_sprite_count++] = (short)i;
    }
}

/* proximity_sprites.c.  An idle emitter within 8192 units that can see the
 * player arms itself with a 10/256 chance per update.  An armed lower-tile
 * emitter (934/935) fires one type-5 shot and disarms; an armed upper-tile
 * emitter (936/937) fires type-4 shots every update while its counter, which
 * advances once per advance_clock, runs from 1 to 3.  Shots are aimed at the
 * player's z + 2000 at speed 512 (activate_sprite_at_position). */
static void fate_update_proximity_sprites(void)
{
    int slot;
    for (slot = 1; slot <= f_actspr_count; slot++)
    {
        short s = f_actspr[slot];
        int tile = sprite[s].picnum;
        if (tile < 934 || tile > 937) continue;

        if (f_actspr_counter[slot] > 0)
        {
            long aim_z = f_z + 2000;
            if (tile < 936)
            {
                fate_actor_fire(s, f_x, f_y, aim_z, 512, 5);
                f_actspr_counter[slot] = 0;
            }
            else
                fate_actor_fire(s, f_x, f_y, aim_z, 512, 4);
            if (f_adv_clock)
            {
                ++f_actspr_counter[slot];
                if (f_actspr_counter[slot] > 3) f_actspr_counter[slot] = 0;
            }
        }
        else
        {
            long dx = f_x - sprite[s].x, dy = f_y - sprite[s].y;
            if (dx < 0) dx = -dx;
            if (dy < 0) dy = -dy;
            if (dx >= 8192 || dy >= 8192) continue;
            if (cansee(sprite[s].x, sprite[s].y, sprite[s].z, sprite[s].sectnum,
                       f_x, f_y, f_z, f_sect) != 1) continue;
            if ((fate_rand() & 0xff) >= 10) continue;
            f_actspr_counter[slot] = 1;
        }
    }
}

/* board_environment_panning.c: scrolling textures.  Floor-pan sectors (tag 4)
 * scroll both floor axes by (clock >> 2) & 255; wall-pan sectors (tag 11) scroll
 * every wall's x by the same; pan walls (wall tag 1) scroll y by ~clock; tag-3
 * sprites spin 12 units per update. */
static void fate_update_panning(void)
{
    int i, w;
    unsigned char pan = (unsigned char)((totalclock >> 2) & 255);

    for (i = 0; i < f_pan_floor_count; i++)
    {
        sector[f_pan_floor_sectors[i]].floorxpanning = pan;
        sector[f_pan_floor_sectors[i]].floorypanning = pan;
    }
    for (i = 0; i < f_pan_wall_sector_count; i++)
    {
        short s = f_pan_wall_sectors[i];
        for (w = sector[s].wallptr; w < sector[s].wallptr + sector[s].wallnum; w++)
            wall[w].xpanning = pan;
    }
    /* update_sector_panning.c: tags 18..29.  Speeds are clock-derived bytes:
     * slow floor = clock>>2, slow ceiling = clock>>4, normal = clock, fast =
     * clock<<2.  18/19/20 floor X, 21/22/23 floor Y, 24/25/26 ceiling X,
     * 27/28/29 ceiling Y, each slow/normal/fast.  [mapping per the author's
     * dispatch-table labels] */
    {
        unsigned char normal = (unsigned char)(totalclock & 255);
        unsigned char fast = (unsigned char)((totalclock << 2) & 255);
        unsigned char floor_slow = pan, ceil_slow = (unsigned char)((totalclock >> 4) & 255);
        for (i = 0; i < f_pan_sector_count; i++)
        {
            short s = f_pan_sectors[i];
            int t = sector[s].lotag - 18, speed = t % 3, axis = t / 3;
            unsigned char v = (speed == 0) ? (axis < 2 ? floor_slow : ceil_slow)
                            : (speed == 1) ? normal : fast;
            if (axis == 0)      sector[s].floorxpanning = v;
            else if (axis == 1) sector[s].floorypanning = v;
            else if (axis == 2) sector[s].ceilingxpanning = v;
            else                sector[s].ceilingypanning = v;
        }
    }
    for (i = 0; i < f_pan_wall_count; i++)
        wall[f_pan_walls[i]].ypanning = (unsigned char)~(unsigned char)(totalclock & 255);
    for (i = 0; i < f_pan_sprite_count; i++)
        sprite[f_pan_sprites[i]].ang = (short)((sprite[f_pan_sprites[i]].ang + 12) & 2047);
}
