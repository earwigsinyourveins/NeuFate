/* fate.h -- Fate (October 18 1996 DOS demo) game layer for the 13Duke port.
 *
 * Ported from the Fate-RE reconstruction (docs/GAMEPLAY.md, docs/START-HOOK.md
 * and src/fate/*.c|*.asm).  See FATE-PORT.md at the repository root for what is
 * ported, what is verified against the original, and what is still missing.
 */
#ifndef FATE_H
#define FATE_H

#include "duke13d.h"

#define FATE_MAXSEQ        256   /* lotag high byte selects the sequence       */
#define FATE_MAXMOVING    1024   /* original limit: error text at count > 1023 */
#define FATE_MAXACTIVESEQ  512   /* original limit: error text at count > 511  */
#define FATE_MAXEVENTS     101   /* original limit: error text at count > 100  */
#define FATE_NUMLEVELS      27   /* 25 selectable + doors + TERM terminator    */

/* One record of the object-sequence table (60 shorts == 120 bytes).
 *   start..end : picnum range stepped by advance_sequences()
 *   final      : picnum left behind (0 = delete the sprite)
 *   next       : sequence stored in the lotag high byte afterwards
 *   debris[j]  : {template type, spread, speed, flag} for up to 12 pieces
 *   sounds[8]  : random impact sounds                                       */
typedef struct
{
    short start, end, final, next;
    short debris[12][4];
    short sounds[8];
} FateSeqDef;

/* sprite templates used for debris (spawn_template_sprite.c) */
#define FATE_NUMTEMPLATES 89
typedef struct
{
    short cstat;
    signed char shade;
    unsigned char pal, clipdist, xrepeat, yrepeat;
    signed char xoffset, yoffset;
    short picnum, ang, xvel, yvel, zvel, statnum, lotag, hitag, extra;
} FateSpriteTemplate;
extern const FateSpriteTemplate fate_templates[FATE_NUMTEMPLATES];

extern FateSeqDef fate_seqdef[FATE_MAXSEQ];
void fate_init_sequences(void);       /* fate_seq.c (generated) */

/* Entry point.  Replaces the Duke3D startup/menu/CON path entirely.
 * Returns the process exit code. */
int  fate_main(int argc, char **argv);

/* Map selection exactly as the original main_load_selection(): case-insensitive
 * match against the fixed 20-byte level-name table.  Returns the level index
 * or -1 ("Not a valid Map name").  On success `filename` receives name+".map". */
int  fate_select_map(const char *name, char *filename);

#endif /* FATE_H */
