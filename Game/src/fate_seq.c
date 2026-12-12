/* fate_seq.c -- Fate object-sequence table (breakable/animated objects).
 *
 * Generated verbatim from Fate-RE src/fate/init_object_sequences.c, which was
 * recovered from the October 18 1996 demo's table initializer at 0x3b609
 * (see tools/data/sequences.json in Fate-RE).  Only the symbol names changed.
 * Sequence index = high byte of a sprite's lotag.  Layout is 60 shorts per
 * record (120 bytes), matching the original stride.
 */
#include "fate.h"

FateSeqDef fate_seqdef[FATE_MAXSEQ];

void fate_init_sequences(void)
{
    /* Sequence 1. */
    fate_seqdef[1].start = 807; fate_seqdef[1].end = 810; fate_seqdef[1].final = 0; fate_seqdef[1].next = 0;
    fate_seqdef[1].sounds[0] = 28; fate_seqdef[1].sounds[1] = 29; fate_seqdef[1].sounds[2] = 30; fate_seqdef[1].sounds[3] = 28;
    fate_seqdef[1].sounds[4] = 29; fate_seqdef[1].sounds[5] = 30; fate_seqdef[1].sounds[6] = 28; fate_seqdef[1].sounds[7] = 29;
    /* Sequence 2. */
    fate_seqdef[2].start = 1184; fate_seqdef[2].end = 1185; fate_seqdef[2].final = 1183; fate_seqdef[2].next = 2;
    /* Sequence 3. */
    fate_seqdef[3].start = 341; fate_seqdef[3].end = 345; fate_seqdef[3].final = 346; fate_seqdef[3].next = 0;
    fate_seqdef[3].debris[0][0] = 4; fate_seqdef[3].debris[0][1] = 1; fate_seqdef[3].debris[0][2] = 3; fate_seqdef[3].debris[0][3] = 1;
    fate_seqdef[3].debris[1][0] = 5; fate_seqdef[3].debris[1][1] = 1; fate_seqdef[3].debris[1][2] = 3; fate_seqdef[3].debris[1][3] = 1;
    fate_seqdef[3].debris[2][0] = 6; fate_seqdef[3].debris[2][1] = 1; fate_seqdef[3].debris[2][2] = 3; fate_seqdef[3].debris[2][3] = 1;
    fate_seqdef[3].debris[3][0] = 7; fate_seqdef[3].debris[3][1] = 1; fate_seqdef[3].debris[3][2] = 3; fate_seqdef[3].debris[3][3] = 1;
    fate_seqdef[3].debris[4][0] = 8; fate_seqdef[3].debris[4][1] = 1; fate_seqdef[3].debris[4][2] = 3; fate_seqdef[3].debris[4][3] = 1;
    fate_seqdef[3].debris[5][0] = 9; fate_seqdef[3].debris[5][1] = 1; fate_seqdef[3].debris[5][2] = 3; fate_seqdef[3].debris[5][3] = 1;
    fate_seqdef[3].debris[6][0] = 10; fate_seqdef[3].debris[6][1] = 1; fate_seqdef[3].debris[6][2] = 3; fate_seqdef[3].debris[6][3] = 1;
    fate_seqdef[3].debris[7][0] = 11; fate_seqdef[3].debris[7][1] = 1; fate_seqdef[3].debris[7][2] = 3; fate_seqdef[3].debris[7][3] = 1;
    fate_seqdef[3].debris[8][0] = 7; fate_seqdef[3].debris[8][1] = 1; fate_seqdef[3].debris[8][2] = 3; fate_seqdef[3].debris[8][3] = 1;
    fate_seqdef[3].debris[9][0] = 8; fate_seqdef[3].debris[9][1] = 1; fate_seqdef[3].debris[9][2] = 3; fate_seqdef[3].debris[9][3] = 1;
    fate_seqdef[3].debris[10][0] = 9; fate_seqdef[3].debris[10][1] = 1; fate_seqdef[3].debris[10][2] = 3; fate_seqdef[3].debris[10][3] = 1;
    fate_seqdef[3].debris[11][0] = 10; fate_seqdef[3].debris[11][1] = 1; fate_seqdef[3].debris[11][2] = 3; fate_seqdef[3].debris[11][3] = 1;
    fate_seqdef[3].sounds[0] = 100; fate_seqdef[3].sounds[1] = 101; fate_seqdef[3].sounds[2] = 102; fate_seqdef[3].sounds[3] = 100;
    fate_seqdef[3].sounds[4] = 101; fate_seqdef[3].sounds[5] = 102; fate_seqdef[3].sounds[6] = 100; fate_seqdef[3].sounds[7] = 101;
    /* Sequence 4. */
    fate_seqdef[4].start = 827; fate_seqdef[4].end = 832; fate_seqdef[4].final = 0; fate_seqdef[4].next = 0;
    fate_seqdef[4].debris[0][0] = 31; fate_seqdef[4].debris[0][1] = 0; fate_seqdef[4].debris[0][2] = 5; fate_seqdef[4].debris[0][3] = 1;
    fate_seqdef[4].debris[1][0] = 32; fate_seqdef[4].debris[1][1] = 0; fate_seqdef[4].debris[1][2] = 5; fate_seqdef[4].debris[1][3] = 1;
    fate_seqdef[4].debris[2][0] = 33; fate_seqdef[4].debris[2][1] = 0; fate_seqdef[4].debris[2][2] = 5; fate_seqdef[4].debris[2][3] = 1;
    fate_seqdef[4].debris[3][0] = 34; fate_seqdef[4].debris[3][1] = 0; fate_seqdef[4].debris[3][2] = 5; fate_seqdef[4].debris[3][3] = 1;
    fate_seqdef[4].debris[4][0] = 31; fate_seqdef[4].debris[4][1] = 0; fate_seqdef[4].debris[4][2] = 5; fate_seqdef[4].debris[4][3] = 1;
    fate_seqdef[4].debris[5][0] = 32; fate_seqdef[4].debris[5][1] = 0; fate_seqdef[4].debris[5][2] = 5; fate_seqdef[4].debris[5][3] = 1;
    fate_seqdef[4].debris[6][0] = 33; fate_seqdef[4].debris[6][1] = 0; fate_seqdef[4].debris[6][2] = 5; fate_seqdef[4].debris[6][3] = 1;
    fate_seqdef[4].debris[7][0] = 34; fate_seqdef[4].debris[7][1] = 0; fate_seqdef[4].debris[7][2] = 5; fate_seqdef[4].debris[7][3] = 1;
    fate_seqdef[4].debris[8][0] = 31; fate_seqdef[4].debris[8][1] = 0; fate_seqdef[4].debris[8][2] = 5; fate_seqdef[4].debris[8][3] = 1;
    fate_seqdef[4].debris[9][0] = 32; fate_seqdef[4].debris[9][1] = 0; fate_seqdef[4].debris[9][2] = 5; fate_seqdef[4].debris[9][3] = 1;
    fate_seqdef[4].debris[10][0] = 33; fate_seqdef[4].debris[10][1] = 0; fate_seqdef[4].debris[10][2] = 5; fate_seqdef[4].debris[10][3] = 1;
    fate_seqdef[4].debris[11][0] = 34; fate_seqdef[4].debris[11][1] = 0; fate_seqdef[4].debris[11][2] = 5; fate_seqdef[4].debris[11][3] = 1;
    fate_seqdef[4].sounds[0] = 93; fate_seqdef[4].sounds[1] = 94; fate_seqdef[4].sounds[2] = 93; fate_seqdef[4].sounds[3] = 93;
    fate_seqdef[4].sounds[4] = 94; fate_seqdef[4].sounds[5] = 96; fate_seqdef[4].sounds[6] = 97; fate_seqdef[4].sounds[7] = 94;
    /* Sequence 5. */
    fate_seqdef[5].start = 2477; fate_seqdef[5].end = 2485; fate_seqdef[5].final = 2486; fate_seqdef[5].next = 11;
    fate_seqdef[5].debris[0][0] = 71; fate_seqdef[5].debris[0][1] = 0; fate_seqdef[5].debris[0][2] = 3; fate_seqdef[5].debris[0][3] = 0;
    fate_seqdef[5].debris[1][0] = 71; fate_seqdef[5].debris[1][1] = 1; fate_seqdef[5].debris[1][2] = 3; fate_seqdef[5].debris[1][3] = 0;
    fate_seqdef[5].debris[2][0] = 71; fate_seqdef[5].debris[2][1] = 1; fate_seqdef[5].debris[2][2] = 4; fate_seqdef[5].debris[2][3] = 0;
    fate_seqdef[5].debris[3][0] = 71; fate_seqdef[5].debris[3][1] = 1; fate_seqdef[5].debris[3][2] = 5; fate_seqdef[5].debris[3][3] = 0;
    fate_seqdef[5].debris[4][0] = 71; fate_seqdef[5].debris[4][1] = 1; fate_seqdef[5].debris[4][2] = 4; fate_seqdef[5].debris[4][3] = 0;
    fate_seqdef[5].debris[5][0] = 71; fate_seqdef[5].debris[5][1] = 1; fate_seqdef[5].debris[5][2] = 4; fate_seqdef[5].debris[5][3] = 0;
    fate_seqdef[5].debris[6][0] = 71; fate_seqdef[5].debris[6][1] = 1; fate_seqdef[5].debris[6][2] = 5; fate_seqdef[5].debris[6][3] = 0;
    fate_seqdef[5].debris[7][0] = 71; fate_seqdef[5].debris[7][1] = 1; fate_seqdef[5].debris[7][2] = 5; fate_seqdef[5].debris[7][3] = 0;
    fate_seqdef[5].sounds[0] = 40; fate_seqdef[5].sounds[1] = 41; fate_seqdef[5].sounds[2] = 42; fate_seqdef[5].sounds[3] = 43;
    fate_seqdef[5].sounds[4] = 44; fate_seqdef[5].sounds[5] = 45; fate_seqdef[5].sounds[6] = 42; fate_seqdef[5].sounds[7] = 40;
    /* Sequence 6. */
    fate_seqdef[6].start = 2552; fate_seqdef[6].end = 2560; fate_seqdef[6].final = 2561; fate_seqdef[6].next = 6;
    /* Sequence 7. */
    fate_seqdef[7].start = 2552; fate_seqdef[7].end = 2560; fate_seqdef[7].final = 2561; fate_seqdef[7].next = 6;
    fate_seqdef[7].debris[0][0] = 25; fate_seqdef[7].debris[0][1] = 1; fate_seqdef[7].debris[0][2] = 5; fate_seqdef[7].debris[0][3] = 0;
    fate_seqdef[7].debris[1][0] = 37; fate_seqdef[7].debris[1][1] = 1; fate_seqdef[7].debris[1][2] = 5; fate_seqdef[7].debris[1][3] = 0;
    fate_seqdef[7].debris[2][0] = 88; fate_seqdef[7].debris[2][1] = 1; fate_seqdef[7].debris[2][2] = 4; fate_seqdef[7].debris[2][3] = 0;
    fate_seqdef[7].debris[3][0] = 88; fate_seqdef[7].debris[3][1] = 1; fate_seqdef[7].debris[3][2] = 5; fate_seqdef[7].debris[3][3] = 0;
    fate_seqdef[7].debris[4][0] = 88; fate_seqdef[7].debris[4][1] = 1; fate_seqdef[7].debris[4][2] = 4; fate_seqdef[7].debris[4][3] = 0;
    fate_seqdef[7].debris[5][0] = 88; fate_seqdef[7].debris[5][1] = 1; fate_seqdef[7].debris[5][2] = 4; fate_seqdef[7].debris[5][3] = 0;
    fate_seqdef[7].debris[6][0] = 88; fate_seqdef[7].debris[6][1] = 1; fate_seqdef[7].debris[6][2] = 5; fate_seqdef[7].debris[6][3] = 0;
    fate_seqdef[7].debris[7][0] = 88; fate_seqdef[7].debris[7][1] = 1; fate_seqdef[7].debris[7][2] = 5; fate_seqdef[7].debris[7][3] = 0;
    fate_seqdef[7].sounds[0] = 60; fate_seqdef[7].sounds[1] = 61; fate_seqdef[7].sounds[2] = 62; fate_seqdef[7].sounds[3] = 63;
    fate_seqdef[7].sounds[4] = 60; fate_seqdef[7].sounds[5] = 61; fate_seqdef[7].sounds[6] = 62; fate_seqdef[7].sounds[7] = 63;
    /* Sequence 8. */
    fate_seqdef[8].start = 2552; fate_seqdef[8].end = 2560; fate_seqdef[8].final = 2561; fate_seqdef[8].next = 6;
    fate_seqdef[8].debris[0][0] = 24; fate_seqdef[8].debris[0][1] = 1; fate_seqdef[8].debris[0][2] = 5; fate_seqdef[8].debris[0][3] = 0;
    fate_seqdef[8].debris[1][0] = 37; fate_seqdef[8].debris[1][1] = 1; fate_seqdef[8].debris[1][2] = 5; fate_seqdef[8].debris[1][3] = 0;
    fate_seqdef[8].debris[2][0] = 88; fate_seqdef[8].debris[2][1] = 1; fate_seqdef[8].debris[2][2] = 4; fate_seqdef[8].debris[2][3] = 0;
    fate_seqdef[8].debris[3][0] = 88; fate_seqdef[8].debris[3][1] = 1; fate_seqdef[8].debris[3][2] = 5; fate_seqdef[8].debris[3][3] = 0;
    fate_seqdef[8].debris[4][0] = 88; fate_seqdef[8].debris[4][1] = 1; fate_seqdef[8].debris[4][2] = 4; fate_seqdef[8].debris[4][3] = 0;
    fate_seqdef[8].debris[5][0] = 88; fate_seqdef[8].debris[5][1] = 1; fate_seqdef[8].debris[5][2] = 4; fate_seqdef[8].debris[5][3] = 0;
    fate_seqdef[8].debris[6][0] = 88; fate_seqdef[8].debris[6][1] = 1; fate_seqdef[8].debris[6][2] = 5; fate_seqdef[8].debris[6][3] = 0;
    fate_seqdef[8].debris[7][0] = 88; fate_seqdef[8].debris[7][1] = 1; fate_seqdef[8].debris[7][2] = 5; fate_seqdef[8].debris[7][3] = 0;
    fate_seqdef[8].sounds[0] = 60; fate_seqdef[8].sounds[1] = 61; fate_seqdef[8].sounds[2] = 62; fate_seqdef[8].sounds[3] = 63;
    fate_seqdef[8].sounds[4] = 60; fate_seqdef[8].sounds[5] = 61; fate_seqdef[8].sounds[6] = 62; fate_seqdef[8].sounds[7] = 63;
    /* Sequence 9. */
    fate_seqdef[9].start = 2552; fate_seqdef[9].end = 2560; fate_seqdef[9].final = 2561; fate_seqdef[9].next = 6;
    fate_seqdef[9].debris[0][0] = 26; fate_seqdef[9].debris[0][1] = 1; fate_seqdef[9].debris[0][2] = 5; fate_seqdef[9].debris[0][3] = 0;
    fate_seqdef[9].debris[1][0] = 37; fate_seqdef[9].debris[1][1] = 1; fate_seqdef[9].debris[1][2] = 5; fate_seqdef[9].debris[1][3] = 0;
    fate_seqdef[9].debris[2][0] = 88; fate_seqdef[9].debris[2][1] = 1; fate_seqdef[9].debris[2][2] = 4; fate_seqdef[9].debris[2][3] = 0;
    fate_seqdef[9].debris[3][0] = 88; fate_seqdef[9].debris[3][1] = 1; fate_seqdef[9].debris[3][2] = 5; fate_seqdef[9].debris[3][3] = 0;
    fate_seqdef[9].debris[4][0] = 88; fate_seqdef[9].debris[4][1] = 1; fate_seqdef[9].debris[4][2] = 4; fate_seqdef[9].debris[4][3] = 0;
    fate_seqdef[9].debris[5][0] = 88; fate_seqdef[9].debris[5][1] = 1; fate_seqdef[9].debris[5][2] = 4; fate_seqdef[9].debris[5][3] = 0;
    fate_seqdef[9].debris[6][0] = 88; fate_seqdef[9].debris[6][1] = 1; fate_seqdef[9].debris[6][2] = 5; fate_seqdef[9].debris[6][3] = 0;
    fate_seqdef[9].debris[7][0] = 88; fate_seqdef[9].debris[7][1] = 1; fate_seqdef[9].debris[7][2] = 5; fate_seqdef[9].debris[7][3] = 0;
    fate_seqdef[9].sounds[0] = 60; fate_seqdef[9].sounds[1] = 61; fate_seqdef[9].sounds[2] = 62; fate_seqdef[9].sounds[3] = 63;
    fate_seqdef[9].sounds[4] = 60; fate_seqdef[9].sounds[5] = 61; fate_seqdef[9].sounds[6] = 62; fate_seqdef[9].sounds[7] = 63;
    /* Sequence 10. */
    fate_seqdef[10].start = 803; fate_seqdef[10].end = 806; fate_seqdef[10].final = 0; fate_seqdef[10].next = 0;
    fate_seqdef[10].sounds[0] = 47; fate_seqdef[10].sounds[1] = 48; fate_seqdef[10].sounds[2] = 49; fate_seqdef[10].sounds[3] = 47;
    fate_seqdef[10].sounds[4] = 48; fate_seqdef[10].sounds[5] = 49; fate_seqdef[10].sounds[6] = 47; fate_seqdef[10].sounds[7] = 48;
    /* Sequence 11. */
    fate_seqdef[11].start = 2396; fate_seqdef[11].end = 2404; fate_seqdef[11].final = 2405; fate_seqdef[11].next = 11;
    /* Sequence 12. */
    fate_seqdef[12].start = 1386; fate_seqdef[12].end = 1386; fate_seqdef[12].final = 1386; fate_seqdef[12].next = 0;
    /* Sequence 13. */
    fate_seqdef[13].start = 910; fate_seqdef[13].end = 915; fate_seqdef[13].final = 0; fate_seqdef[13].next = 0;
    fate_seqdef[13].debris[0][0] = 41; fate_seqdef[13].debris[0][1] = 1; fate_seqdef[13].debris[0][2] = 3; fate_seqdef[13].debris[0][3] = 1;
    fate_seqdef[13].debris[1][0] = 41; fate_seqdef[13].debris[1][1] = 1; fate_seqdef[13].debris[1][2] = 3; fate_seqdef[13].debris[1][3] = 1;
    fate_seqdef[13].debris[2][0] = 41; fate_seqdef[13].debris[2][1] = 1; fate_seqdef[13].debris[2][2] = 3; fate_seqdef[13].debris[2][3] = 1;
    fate_seqdef[13].debris[3][0] = 41; fate_seqdef[13].debris[3][1] = 1; fate_seqdef[13].debris[3][2] = 3; fate_seqdef[13].debris[3][3] = 1;
    fate_seqdef[13].debris[4][0] = 41; fate_seqdef[13].debris[4][1] = 1; fate_seqdef[13].debris[4][2] = 3; fate_seqdef[13].debris[4][3] = 1;
    fate_seqdef[13].debris[5][0] = 41; fate_seqdef[13].debris[5][1] = 1; fate_seqdef[13].debris[5][2] = 3; fate_seqdef[13].debris[5][3] = 1;
    fate_seqdef[13].debris[6][0] = 41; fate_seqdef[13].debris[6][1] = 1; fate_seqdef[13].debris[6][2] = 3; fate_seqdef[13].debris[6][3] = 1;
    fate_seqdef[13].debris[7][0] = 41; fate_seqdef[13].debris[7][1] = 1; fate_seqdef[13].debris[7][2] = 3; fate_seqdef[13].debris[7][3] = 1;
    fate_seqdef[13].debris[8][0] = 41; fate_seqdef[13].debris[8][1] = 1; fate_seqdef[13].debris[8][2] = 3; fate_seqdef[13].debris[8][3] = 1;
    fate_seqdef[13].debris[9][0] = 41; fate_seqdef[13].debris[9][1] = 1; fate_seqdef[13].debris[9][2] = 3; fate_seqdef[13].debris[9][3] = 1;
    fate_seqdef[13].debris[10][0] = 41; fate_seqdef[13].debris[10][1] = 1; fate_seqdef[13].debris[10][2] = 3; fate_seqdef[13].debris[10][3] = 1;
    fate_seqdef[13].debris[11][0] = 41; fate_seqdef[13].debris[11][1] = 1; fate_seqdef[13].debris[11][2] = 3; fate_seqdef[13].debris[11][3] = 1;
    fate_seqdef[13].sounds[0] = 95; fate_seqdef[13].sounds[1] = 96; fate_seqdef[13].sounds[2] = 97; fate_seqdef[13].sounds[3] = 98;
    fate_seqdef[13].sounds[4] = 95; fate_seqdef[13].sounds[5] = 96; fate_seqdef[13].sounds[6] = 97; fate_seqdef[13].sounds[7] = 98;
    /* Sequence 14. */
    fate_seqdef[14].start = 859; fate_seqdef[14].end = 861; fate_seqdef[14].final = 858; fate_seqdef[14].next = 14;
    /* Sequence 15. */
    fate_seqdef[15].start = 910; fate_seqdef[15].end = 915; fate_seqdef[15].final = 0; fate_seqdef[15].next = 0;
    fate_seqdef[15].debris[0][0] = 42; fate_seqdef[15].debris[0][1] = 0; fate_seqdef[15].debris[0][2] = 5; fate_seqdef[15].debris[0][3] = 1;
    fate_seqdef[15].debris[1][0] = 42; fate_seqdef[15].debris[1][1] = 0; fate_seqdef[15].debris[1][2] = 5; fate_seqdef[15].debris[1][3] = 1;
    fate_seqdef[15].debris[2][0] = 42; fate_seqdef[15].debris[2][1] = 0; fate_seqdef[15].debris[2][2] = 5; fate_seqdef[15].debris[2][3] = 1;
    fate_seqdef[15].debris[3][0] = 42; fate_seqdef[15].debris[3][1] = 0; fate_seqdef[15].debris[3][2] = 5; fate_seqdef[15].debris[3][3] = 1;
    fate_seqdef[15].debris[4][0] = 42; fate_seqdef[15].debris[4][1] = 0; fate_seqdef[15].debris[4][2] = 5; fate_seqdef[15].debris[4][3] = 1;
    fate_seqdef[15].debris[5][0] = 42; fate_seqdef[15].debris[5][1] = 0; fate_seqdef[15].debris[5][2] = 5; fate_seqdef[15].debris[5][3] = 1;
    fate_seqdef[15].debris[6][0] = 42; fate_seqdef[15].debris[6][1] = 0; fate_seqdef[15].debris[6][2] = 5; fate_seqdef[15].debris[6][3] = 1;
    fate_seqdef[15].debris[7][0] = 42; fate_seqdef[15].debris[7][1] = 0; fate_seqdef[15].debris[7][2] = 5; fate_seqdef[15].debris[7][3] = 1;
    fate_seqdef[15].debris[8][0] = 42; fate_seqdef[15].debris[8][1] = 0; fate_seqdef[15].debris[8][2] = 5; fate_seqdef[15].debris[8][3] = 1;
    fate_seqdef[15].debris[9][0] = 42; fate_seqdef[15].debris[9][1] = 0; fate_seqdef[15].debris[9][2] = 5; fate_seqdef[15].debris[9][3] = 1;
    fate_seqdef[15].debris[10][0] = 42; fate_seqdef[15].debris[10][1] = 0; fate_seqdef[15].debris[10][2] = 5; fate_seqdef[15].debris[10][3] = 1;
    fate_seqdef[15].debris[11][0] = 42; fate_seqdef[15].debris[11][1] = 0; fate_seqdef[15].debris[11][2] = 5; fate_seqdef[15].debris[11][3] = 1;
    fate_seqdef[15].sounds[0] = 99; fate_seqdef[15].sounds[1] = 99; fate_seqdef[15].sounds[2] = 99; fate_seqdef[15].sounds[3] = 99;
    fate_seqdef[15].sounds[4] = 99; fate_seqdef[15].sounds[5] = 99; fate_seqdef[15].sounds[6] = 99; fate_seqdef[15].sounds[7] = 99;
    /* Sequence 16. */
    fate_seqdef[16].start = 910; fate_seqdef[16].end = 915; fate_seqdef[16].final = 0; fate_seqdef[16].next = 0;
    fate_seqdef[16].debris[0][0] = 31; fate_seqdef[16].debris[0][1] = 0; fate_seqdef[16].debris[0][2] = 5; fate_seqdef[16].debris[0][3] = 1;
    fate_seqdef[16].debris[1][0] = 32; fate_seqdef[16].debris[1][1] = 0; fate_seqdef[16].debris[1][2] = 5; fate_seqdef[16].debris[1][3] = 1;
    fate_seqdef[16].sounds[0] = 95; fate_seqdef[16].sounds[1] = 96; fate_seqdef[16].sounds[2] = 97; fate_seqdef[16].sounds[3] = 98;
    fate_seqdef[16].sounds[4] = 95; fate_seqdef[16].sounds[5] = 96; fate_seqdef[16].sounds[6] = 97; fate_seqdef[16].sounds[7] = 98;
    /* Sequence 17. */
    fate_seqdef[17].start = 2477; fate_seqdef[17].end = 2485; fate_seqdef[17].final = 2486; fate_seqdef[17].next = 11;
    fate_seqdef[17].debris[0][0] = 44; fate_seqdef[17].debris[0][1] = 1; fate_seqdef[17].debris[0][2] = 5; fate_seqdef[17].debris[0][3] = 0;
    fate_seqdef[17].debris[1][0] = 71; fate_seqdef[17].debris[1][1] = 1; fate_seqdef[17].debris[1][2] = 3; fate_seqdef[17].debris[1][3] = 0;
    fate_seqdef[17].debris[2][0] = 71; fate_seqdef[17].debris[2][1] = 1; fate_seqdef[17].debris[2][2] = 4; fate_seqdef[17].debris[2][3] = 0;
    fate_seqdef[17].debris[3][0] = 71; fate_seqdef[17].debris[3][1] = 1; fate_seqdef[17].debris[3][2] = 5; fate_seqdef[17].debris[3][3] = 0;
    fate_seqdef[17].debris[4][0] = 71; fate_seqdef[17].debris[4][1] = 1; fate_seqdef[17].debris[4][2] = 4; fate_seqdef[17].debris[4][3] = 0;
    fate_seqdef[17].debris[5][0] = 71; fate_seqdef[17].debris[5][1] = 1; fate_seqdef[17].debris[5][2] = 4; fate_seqdef[17].debris[5][3] = 0;
    fate_seqdef[17].debris[6][0] = 71; fate_seqdef[17].debris[6][1] = 1; fate_seqdef[17].debris[6][2] = 5; fate_seqdef[17].debris[6][3] = 0;
    fate_seqdef[17].sounds[0] = 40; fate_seqdef[17].sounds[1] = 41; fate_seqdef[17].sounds[2] = 42; fate_seqdef[17].sounds[3] = 43;
    fate_seqdef[17].sounds[4] = 44; fate_seqdef[17].sounds[5] = 45; fate_seqdef[17].sounds[6] = 40; fate_seqdef[17].sounds[7] = 41;
    /* Sequence 18. */
    fate_seqdef[18].start = 2477; fate_seqdef[18].end = 2485; fate_seqdef[18].final = 2486; fate_seqdef[18].next = 11;
    fate_seqdef[18].debris[0][0] = 45; fate_seqdef[18].debris[0][1] = 1; fate_seqdef[18].debris[0][2] = 5; fate_seqdef[18].debris[0][3] = 0;
    fate_seqdef[18].debris[1][0] = 71; fate_seqdef[18].debris[1][1] = 1; fate_seqdef[18].debris[1][2] = 3; fate_seqdef[18].debris[1][3] = 0;
    fate_seqdef[18].debris[2][0] = 71; fate_seqdef[18].debris[2][1] = 1; fate_seqdef[18].debris[2][2] = 4; fate_seqdef[18].debris[2][3] = 0;
    fate_seqdef[18].debris[3][0] = 71; fate_seqdef[18].debris[3][1] = 1; fate_seqdef[18].debris[3][2] = 5; fate_seqdef[18].debris[3][3] = 0;
    fate_seqdef[18].debris[4][0] = 71; fate_seqdef[18].debris[4][1] = 1; fate_seqdef[18].debris[4][2] = 4; fate_seqdef[18].debris[4][3] = 0;
    fate_seqdef[18].debris[5][0] = 71; fate_seqdef[18].debris[5][1] = 1; fate_seqdef[18].debris[5][2] = 4; fate_seqdef[18].debris[5][3] = 0;
    fate_seqdef[18].debris[6][0] = 71; fate_seqdef[18].debris[6][1] = 1; fate_seqdef[18].debris[6][2] = 5; fate_seqdef[18].debris[6][3] = 0;
    fate_seqdef[18].sounds[0] = 40; fate_seqdef[18].sounds[1] = 41; fate_seqdef[18].sounds[2] = 42; fate_seqdef[18].sounds[3] = 43;
    fate_seqdef[18].sounds[4] = 44; fate_seqdef[18].sounds[5] = 45; fate_seqdef[18].sounds[6] = 40; fate_seqdef[18].sounds[7] = 41;
    /* Sequence 19. */
    fate_seqdef[19].start = 2477; fate_seqdef[19].end = 2485; fate_seqdef[19].final = 2486; fate_seqdef[19].next = 11;
    fate_seqdef[19].debris[0][0] = 46; fate_seqdef[19].debris[0][1] = 1; fate_seqdef[19].debris[0][2] = 5; fate_seqdef[19].debris[0][3] = 0;
    fate_seqdef[19].debris[1][0] = 71; fate_seqdef[19].debris[1][1] = 1; fate_seqdef[19].debris[1][2] = 3; fate_seqdef[19].debris[1][3] = 0;
    fate_seqdef[19].debris[2][0] = 71; fate_seqdef[19].debris[2][1] = 1; fate_seqdef[19].debris[2][2] = 4; fate_seqdef[19].debris[2][3] = 0;
    fate_seqdef[19].debris[3][0] = 71; fate_seqdef[19].debris[3][1] = 1; fate_seqdef[19].debris[3][2] = 5; fate_seqdef[19].debris[3][3] = 0;
    fate_seqdef[19].debris[4][0] = 71; fate_seqdef[19].debris[4][1] = 1; fate_seqdef[19].debris[4][2] = 4; fate_seqdef[19].debris[4][3] = 0;
    fate_seqdef[19].debris[5][0] = 71; fate_seqdef[19].debris[5][1] = 1; fate_seqdef[19].debris[5][2] = 4; fate_seqdef[19].debris[5][3] = 0;
    fate_seqdef[19].debris[6][0] = 71; fate_seqdef[19].debris[6][1] = 1; fate_seqdef[19].debris[6][2] = 5; fate_seqdef[19].debris[6][3] = 0;
    fate_seqdef[19].sounds[0] = 40; fate_seqdef[19].sounds[1] = 41; fate_seqdef[19].sounds[2] = 42; fate_seqdef[19].sounds[3] = 43;
    fate_seqdef[19].sounds[4] = 44; fate_seqdef[19].sounds[5] = 45; fate_seqdef[19].sounds[6] = 40; fate_seqdef[19].sounds[7] = 41;
    /* Sequence 20. */
    fate_seqdef[20].start = 2477; fate_seqdef[20].end = 2485; fate_seqdef[20].final = 2486; fate_seqdef[20].next = 11;
    fate_seqdef[20].debris[0][0] = 47; fate_seqdef[20].debris[0][1] = 1; fate_seqdef[20].debris[0][2] = 5; fate_seqdef[20].debris[0][3] = 0;
    fate_seqdef[20].debris[1][0] = 71; fate_seqdef[20].debris[1][1] = 1; fate_seqdef[20].debris[1][2] = 3; fate_seqdef[20].debris[1][3] = 0;
    fate_seqdef[20].debris[2][0] = 71; fate_seqdef[20].debris[2][1] = 1; fate_seqdef[20].debris[2][2] = 4; fate_seqdef[20].debris[2][3] = 0;
    fate_seqdef[20].debris[3][0] = 71; fate_seqdef[20].debris[3][1] = 1; fate_seqdef[20].debris[3][2] = 5; fate_seqdef[20].debris[3][3] = 0;
    fate_seqdef[20].debris[4][0] = 71; fate_seqdef[20].debris[4][1] = 1; fate_seqdef[20].debris[4][2] = 4; fate_seqdef[20].debris[4][3] = 0;
    fate_seqdef[20].debris[5][0] = 71; fate_seqdef[20].debris[5][1] = 1; fate_seqdef[20].debris[5][2] = 4; fate_seqdef[20].debris[5][3] = 0;
    fate_seqdef[20].debris[6][0] = 71; fate_seqdef[20].debris[6][1] = 1; fate_seqdef[20].debris[6][2] = 5; fate_seqdef[20].debris[6][3] = 0;
    fate_seqdef[20].sounds[0] = 40; fate_seqdef[20].sounds[1] = 41; fate_seqdef[20].sounds[2] = 42; fate_seqdef[20].sounds[3] = 43;
    fate_seqdef[20].sounds[4] = 44; fate_seqdef[20].sounds[5] = 45; fate_seqdef[20].sounds[6] = 40; fate_seqdef[20].sounds[7] = 41;
    /* Sequence 21. */
    fate_seqdef[21].start = 2477; fate_seqdef[21].end = 2485; fate_seqdef[21].final = 2486; fate_seqdef[21].next = 11;
    fate_seqdef[21].debris[0][0] = 48; fate_seqdef[21].debris[0][1] = 1; fate_seqdef[21].debris[0][2] = 5; fate_seqdef[21].debris[0][3] = 0;
    fate_seqdef[21].debris[1][0] = 71; fate_seqdef[21].debris[1][1] = 1; fate_seqdef[21].debris[1][2] = 3; fate_seqdef[21].debris[1][3] = 0;
    fate_seqdef[21].debris[2][0] = 71; fate_seqdef[21].debris[2][1] = 1; fate_seqdef[21].debris[2][2] = 4; fate_seqdef[21].debris[2][3] = 0;
    fate_seqdef[21].debris[3][0] = 71; fate_seqdef[21].debris[3][1] = 1; fate_seqdef[21].debris[3][2] = 5; fate_seqdef[21].debris[3][3] = 0;
    fate_seqdef[21].debris[4][0] = 71; fate_seqdef[21].debris[4][1] = 1; fate_seqdef[21].debris[4][2] = 4; fate_seqdef[21].debris[4][3] = 0;
    fate_seqdef[21].debris[5][0] = 71; fate_seqdef[21].debris[5][1] = 1; fate_seqdef[21].debris[5][2] = 4; fate_seqdef[21].debris[5][3] = 0;
    fate_seqdef[21].debris[6][0] = 71; fate_seqdef[21].debris[6][1] = 1; fate_seqdef[21].debris[6][2] = 5; fate_seqdef[21].debris[6][3] = 0;
    fate_seqdef[21].sounds[0] = 40; fate_seqdef[21].sounds[1] = 41; fate_seqdef[21].sounds[2] = 42; fate_seqdef[21].sounds[3] = 43;
    fate_seqdef[21].sounds[4] = 44; fate_seqdef[21].sounds[5] = 45; fate_seqdef[21].sounds[6] = 40; fate_seqdef[21].sounds[7] = 41;
    /* Sequence 22. */
    fate_seqdef[22].start = 2477; fate_seqdef[22].end = 2485; fate_seqdef[22].final = 2486; fate_seqdef[22].next = 11;
    fate_seqdef[22].debris[0][0] = 49; fate_seqdef[22].debris[0][1] = 1; fate_seqdef[22].debris[0][2] = 5; fate_seqdef[22].debris[0][3] = 0;
    fate_seqdef[22].debris[1][0] = 71; fate_seqdef[22].debris[1][1] = 1; fate_seqdef[22].debris[1][2] = 3; fate_seqdef[22].debris[1][3] = 0;
    fate_seqdef[22].debris[2][0] = 71; fate_seqdef[22].debris[2][1] = 1; fate_seqdef[22].debris[2][2] = 4; fate_seqdef[22].debris[2][3] = 0;
    fate_seqdef[22].debris[3][0] = 71; fate_seqdef[22].debris[3][1] = 1; fate_seqdef[22].debris[3][2] = 5; fate_seqdef[22].debris[3][3] = 0;
    fate_seqdef[22].debris[4][0] = 71; fate_seqdef[22].debris[4][1] = 1; fate_seqdef[22].debris[4][2] = 4; fate_seqdef[22].debris[4][3] = 0;
    fate_seqdef[22].debris[5][0] = 71; fate_seqdef[22].debris[5][1] = 1; fate_seqdef[22].debris[5][2] = 4; fate_seqdef[22].debris[5][3] = 0;
    fate_seqdef[22].debris[6][0] = 71; fate_seqdef[22].debris[6][1] = 1; fate_seqdef[22].debris[6][2] = 5; fate_seqdef[22].debris[6][3] = 0;
    fate_seqdef[22].sounds[0] = 40; fate_seqdef[22].sounds[1] = 41; fate_seqdef[22].sounds[2] = 42; fate_seqdef[22].sounds[3] = 43;
    fate_seqdef[22].sounds[4] = 44; fate_seqdef[22].sounds[5] = 45; fate_seqdef[22].sounds[6] = 40; fate_seqdef[22].sounds[7] = 41;
    /* Sequence 23. */
    fate_seqdef[23].start = 2477; fate_seqdef[23].end = 2485; fate_seqdef[23].final = 2486; fate_seqdef[23].next = 11;
    fate_seqdef[23].debris[0][0] = 50; fate_seqdef[23].debris[0][1] = 1; fate_seqdef[23].debris[0][2] = 5; fate_seqdef[23].debris[0][3] = 0;
    fate_seqdef[23].debris[1][0] = 71; fate_seqdef[23].debris[1][1] = 1; fate_seqdef[23].debris[1][2] = 3; fate_seqdef[23].debris[1][3] = 0;
    fate_seqdef[23].debris[2][0] = 71; fate_seqdef[23].debris[2][1] = 1; fate_seqdef[23].debris[2][2] = 4; fate_seqdef[23].debris[2][3] = 0;
    fate_seqdef[23].debris[3][0] = 71; fate_seqdef[23].debris[3][1] = 1; fate_seqdef[23].debris[3][2] = 5; fate_seqdef[23].debris[3][3] = 0;
    fate_seqdef[23].debris[4][0] = 71; fate_seqdef[23].debris[4][1] = 1; fate_seqdef[23].debris[4][2] = 4; fate_seqdef[23].debris[4][3] = 0;
    fate_seqdef[23].debris[5][0] = 71; fate_seqdef[23].debris[5][1] = 1; fate_seqdef[23].debris[5][2] = 4; fate_seqdef[23].debris[5][3] = 0;
    fate_seqdef[23].debris[6][0] = 71; fate_seqdef[23].debris[6][1] = 1; fate_seqdef[23].debris[6][2] = 5; fate_seqdef[23].debris[6][3] = 0;
    fate_seqdef[23].sounds[0] = 40; fate_seqdef[23].sounds[1] = 41; fate_seqdef[23].sounds[2] = 42; fate_seqdef[23].sounds[3] = 43;
    fate_seqdef[23].sounds[4] = 44; fate_seqdef[23].sounds[5] = 45; fate_seqdef[23].sounds[6] = 40; fate_seqdef[23].sounds[7] = 41;
    /* Sequence 24. */
    fate_seqdef[24].start = 2477; fate_seqdef[24].end = 2485; fate_seqdef[24].final = 2486; fate_seqdef[24].next = 11;
    fate_seqdef[24].debris[0][0] = 51; fate_seqdef[24].debris[0][1] = 1; fate_seqdef[24].debris[0][2] = 5; fate_seqdef[24].debris[0][3] = 0;
    fate_seqdef[24].debris[1][0] = 71; fate_seqdef[24].debris[1][1] = 1; fate_seqdef[24].debris[1][2] = 3; fate_seqdef[24].debris[1][3] = 0;
    fate_seqdef[24].debris[2][0] = 71; fate_seqdef[24].debris[2][1] = 1; fate_seqdef[24].debris[2][2] = 4; fate_seqdef[24].debris[2][3] = 0;
    fate_seqdef[24].debris[3][0] = 71; fate_seqdef[24].debris[3][1] = 1; fate_seqdef[24].debris[3][2] = 5; fate_seqdef[24].debris[3][3] = 0;
    fate_seqdef[24].debris[4][0] = 71; fate_seqdef[24].debris[4][1] = 1; fate_seqdef[24].debris[4][2] = 4; fate_seqdef[24].debris[4][3] = 0;
    fate_seqdef[24].debris[5][0] = 71; fate_seqdef[24].debris[5][1] = 1; fate_seqdef[24].debris[5][2] = 4; fate_seqdef[24].debris[5][3] = 0;
    fate_seqdef[24].debris[6][0] = 71; fate_seqdef[24].debris[6][1] = 1; fate_seqdef[24].debris[6][2] = 5; fate_seqdef[24].debris[6][3] = 0;
    fate_seqdef[24].sounds[0] = 40; fate_seqdef[24].sounds[1] = 41; fate_seqdef[24].sounds[2] = 42; fate_seqdef[24].sounds[3] = 43;
    fate_seqdef[24].sounds[4] = 44; fate_seqdef[24].sounds[5] = 45; fate_seqdef[24].sounds[6] = 40; fate_seqdef[24].sounds[7] = 41;
    /* Sequence 25. */
    fate_seqdef[25].start = 1362; fate_seqdef[25].end = 1363; fate_seqdef[25].final = 1363; fate_seqdef[25].next = 0;
    fate_seqdef[25].sounds[0] = 103; fate_seqdef[25].sounds[1] = 104; fate_seqdef[25].sounds[2] = 103; fate_seqdef[25].sounds[3] = 104;
    fate_seqdef[25].sounds[4] = 103; fate_seqdef[25].sounds[5] = 104; fate_seqdef[25].sounds[6] = 103; fate_seqdef[25].sounds[7] = 104;
    /* Sequence 26. */
    fate_seqdef[26].start = 2772; fate_seqdef[26].end = 2780; fate_seqdef[26].final = 2781; fate_seqdef[26].next = 27;
    fate_seqdef[26].debris[1][0] = 71; fate_seqdef[26].debris[1][1] = 1; fate_seqdef[26].debris[1][2] = 3; fate_seqdef[26].debris[1][3] = 0;
    fate_seqdef[26].debris[2][0] = 71; fate_seqdef[26].debris[2][1] = 1; fate_seqdef[26].debris[2][2] = 4; fate_seqdef[26].debris[2][3] = 0;
    fate_seqdef[26].debris[3][0] = 71; fate_seqdef[26].debris[3][1] = 1; fate_seqdef[26].debris[3][2] = 5; fate_seqdef[26].debris[3][3] = 0;
    fate_seqdef[26].debris[4][0] = 71; fate_seqdef[26].debris[4][1] = 1; fate_seqdef[26].debris[4][2] = 4; fate_seqdef[26].debris[4][3] = 0;
    fate_seqdef[26].debris[5][0] = 71; fate_seqdef[26].debris[5][1] = 1; fate_seqdef[26].debris[5][2] = 4; fate_seqdef[26].debris[5][3] = 0;
    fate_seqdef[26].debris[6][0] = 71; fate_seqdef[26].debris[6][1] = 1; fate_seqdef[26].debris[6][2] = 5; fate_seqdef[26].debris[6][3] = 0;
    fate_seqdef[26].sounds[0] = 75; fate_seqdef[26].sounds[1] = 76; fate_seqdef[26].sounds[2] = 77; fate_seqdef[26].sounds[3] = 78;
    fate_seqdef[26].sounds[4] = 75; fate_seqdef[26].sounds[5] = 76; fate_seqdef[26].sounds[6] = 77; fate_seqdef[26].sounds[7] = 78;
    /* Sequence 27. */
    fate_seqdef[27].start = 2772; fate_seqdef[27].end = 2780; fate_seqdef[27].final = 2781; fate_seqdef[27].next = 27;
    /* Sequence 28: prison door first stage. */
    fate_seqdef[28].start = 1516; fate_seqdef[28].end = 1516; fate_seqdef[28].final = 1516; fate_seqdef[28].next = 29;
    fate_seqdef[28].sounds[0] = 103; fate_seqdef[28].sounds[1] = 104; fate_seqdef[28].sounds[2] = 103; fate_seqdef[28].sounds[3] = 104;
    fate_seqdef[28].sounds[4] = 103; fate_seqdef[28].sounds[5] = 104; fate_seqdef[28].sounds[6] = 103; fate_seqdef[28].sounds[7] = 104;
    /* Sequence 29: prison door second stage. */
    fate_seqdef[29].start = 1517; fate_seqdef[29].end = 1521; fate_seqdef[29].final = 1521; fate_seqdef[29].next = 0;
    fate_seqdef[29].debris[0][0] = 59; fate_seqdef[29].debris[0][1] = 1; fate_seqdef[29].debris[0][2] = 4; fate_seqdef[29].debris[0][3] = 0;
    fate_seqdef[29].debris[1][0] = 60; fate_seqdef[29].debris[1][1] = 2; fate_seqdef[29].debris[1][2] = 3; fate_seqdef[29].debris[1][3] = 0;
    fate_seqdef[29].debris[2][0] = 61; fate_seqdef[29].debris[2][1] = 2; fate_seqdef[29].debris[2][2] = 5; fate_seqdef[29].debris[2][3] = 0;
    fate_seqdef[29].debris[3][0] = 62; fate_seqdef[29].debris[3][1] = 2; fate_seqdef[29].debris[3][2] = 3; fate_seqdef[29].debris[3][3] = 0;
    fate_seqdef[29].debris[4][0] = 63; fate_seqdef[29].debris[4][1] = 2; fate_seqdef[29].debris[4][2] = 2; fate_seqdef[29].debris[4][3] = 0;
    fate_seqdef[29].debris[5][0] = 64; fate_seqdef[29].debris[5][1] = 2; fate_seqdef[29].debris[5][2] = 4; fate_seqdef[29].debris[5][3] = 0;
    fate_seqdef[29].debris[6][0] = 65; fate_seqdef[29].debris[6][1] = 2; fate_seqdef[29].debris[6][2] = 4; fate_seqdef[29].debris[6][3] = 0;
    fate_seqdef[29].debris[7][0] = 62; fate_seqdef[29].debris[7][1] = 2; fate_seqdef[29].debris[7][2] = 3; fate_seqdef[29].debris[7][3] = 0;
    fate_seqdef[29].debris[8][0] = 63; fate_seqdef[29].debris[8][1] = 2; fate_seqdef[29].debris[8][2] = 2; fate_seqdef[29].debris[8][3] = 0;
    fate_seqdef[29].debris[9][0] = 64; fate_seqdef[29].debris[9][1] = 2; fate_seqdef[29].debris[9][2] = 4; fate_seqdef[29].debris[9][3] = 0;
    fate_seqdef[29].debris[10][0] = 65; fate_seqdef[29].debris[10][1] = 1; fate_seqdef[29].debris[10][2] = 2; fate_seqdef[29].debris[10][3] = 0;
    fate_seqdef[29].sounds[0] = 103; fate_seqdef[29].sounds[1] = 104; fate_seqdef[29].sounds[2] = 103; fate_seqdef[29].sounds[3] = 104;
    fate_seqdef[29].sounds[4] = 103; fate_seqdef[29].sounds[5] = 104; fate_seqdef[29].sounds[6] = 103; fate_seqdef[29].sounds[7] = 104;
    /* Sequence 30. */
    fate_seqdef[30].start = 1524; fate_seqdef[30].end = 1524; fate_seqdef[30].final = 1524; fate_seqdef[30].next = 0;
    /* Sequence 31. */
    fate_seqdef[31].start = 1525; fate_seqdef[31].end = 1525; fate_seqdef[31].final = 1525; fate_seqdef[31].next = 0;
    fate_seqdef[31].debris[0][0] = 4; fate_seqdef[31].debris[0][1] = 1; fate_seqdef[31].debris[0][2] = 5; fate_seqdef[31].debris[0][3] = 1;
    fate_seqdef[31].debris[1][0] = 5; fate_seqdef[31].debris[1][1] = 1; fate_seqdef[31].debris[1][2] = 4; fate_seqdef[31].debris[1][3] = 1;
    fate_seqdef[31].debris[2][0] = 6; fate_seqdef[31].debris[2][1] = 1; fate_seqdef[31].debris[2][2] = 6; fate_seqdef[31].debris[2][3] = 1;
    fate_seqdef[31].debris[3][0] = 7; fate_seqdef[31].debris[3][1] = 1; fate_seqdef[31].debris[3][2] = 5; fate_seqdef[31].debris[3][3] = 1;
    fate_seqdef[31].debris[4][0] = 8; fate_seqdef[31].debris[4][1] = 1; fate_seqdef[31].debris[4][2] = 5; fate_seqdef[31].debris[4][3] = 1;
    fate_seqdef[31].debris[5][0] = 9; fate_seqdef[31].debris[5][1] = 1; fate_seqdef[31].debris[5][2] = 6; fate_seqdef[31].debris[5][3] = 1;
    fate_seqdef[31].debris[6][0] = 10; fate_seqdef[31].debris[6][1] = 1; fate_seqdef[31].debris[6][2] = 5; fate_seqdef[31].debris[6][3] = 1;
    fate_seqdef[31].debris[7][0] = 11; fate_seqdef[31].debris[7][1] = 1; fate_seqdef[31].debris[7][2] = 4; fate_seqdef[31].debris[7][3] = 1;
    fate_seqdef[31].debris[8][0] = 7; fate_seqdef[31].debris[8][1] = 1; fate_seqdef[31].debris[8][2] = 4; fate_seqdef[31].debris[8][3] = 1;
    fate_seqdef[31].debris[9][0] = 8; fate_seqdef[31].debris[9][1] = 1; fate_seqdef[31].debris[9][2] = 5; fate_seqdef[31].debris[9][3] = 1;
    fate_seqdef[31].debris[10][0] = 9; fate_seqdef[31].debris[10][1] = 1; fate_seqdef[31].debris[10][2] = 4; fate_seqdef[31].debris[10][3] = 1;
    fate_seqdef[31].debris[11][0] = 10; fate_seqdef[31].debris[11][1] = 1; fate_seqdef[31].debris[11][2] = 3; fate_seqdef[31].debris[11][3] = 1;
    fate_seqdef[31].sounds[0] = 100; fate_seqdef[31].sounds[1] = 101; fate_seqdef[31].sounds[2] = 102; fate_seqdef[31].sounds[3] = 100;
    fate_seqdef[31].sounds[4] = 101; fate_seqdef[31].sounds[5] = 102; fate_seqdef[31].sounds[6] = 100; fate_seqdef[31].sounds[7] = 101;
    /* Sequence 32. */
    fate_seqdef[32].start = 1402; fate_seqdef[32].end = 1402; fate_seqdef[32].final = 1402; fate_seqdef[32].next = 0;
    /* Sequence 33. */
    fate_seqdef[33].start = 1400; fate_seqdef[33].end = 1400; fate_seqdef[33].final = 1400; fate_seqdef[33].next = 0;
    /* Sequence 34. */
    fate_seqdef[34].start = 1392; fate_seqdef[34].end = 1392; fate_seqdef[34].final = 1392; fate_seqdef[34].next = 35;
    /* Sequence 35. */
    fate_seqdef[35].start = 1393; fate_seqdef[35].end = 1393; fate_seqdef[35].final = 1393; fate_seqdef[35].next = 36;
    /* Sequence 36. */
    fate_seqdef[36].start = 1393; fate_seqdef[36].end = 1393; fate_seqdef[36].final = 1393; fate_seqdef[36].next = 0;
    /* Sequence 37. */
    fate_seqdef[37].start = 1398; fate_seqdef[37].end = 1398; fate_seqdef[37].final = 1398; fate_seqdef[37].next = 42;
    /* Sequence 38. */
    fate_seqdef[38].start = 1291; fate_seqdef[38].end = 1291; fate_seqdef[38].final = 1291; fate_seqdef[38].next = 0;
    fate_seqdef[38].debris[0][0] = 3; fate_seqdef[38].debris[0][1] = 1; fate_seqdef[38].debris[0][2] = 6; fate_seqdef[38].debris[0][3] = 0;
    fate_seqdef[38].debris[1][0] = 3; fate_seqdef[38].debris[1][1] = 1; fate_seqdef[38].debris[1][2] = 5; fate_seqdef[38].debris[1][3] = 0;
    fate_seqdef[38].debris[2][0] = 3; fate_seqdef[38].debris[2][1] = 1; fate_seqdef[38].debris[2][2] = 5; fate_seqdef[38].debris[2][3] = 0;
    fate_seqdef[38].debris[3][0] = 3; fate_seqdef[38].debris[3][1] = 1; fate_seqdef[38].debris[3][2] = 5; fate_seqdef[38].debris[3][3] = 0;
    fate_seqdef[38].debris[4][0] = 3; fate_seqdef[38].debris[4][1] = 1; fate_seqdef[38].debris[4][2] = 5; fate_seqdef[38].debris[4][3] = 0;
    fate_seqdef[38].debris[5][0] = 3; fate_seqdef[38].debris[5][1] = 1; fate_seqdef[38].debris[5][2] = 5; fate_seqdef[38].debris[5][3] = 0;
    fate_seqdef[38].debris[6][0] = 4; fate_seqdef[38].debris[6][1] = 1; fate_seqdef[38].debris[6][2] = 6; fate_seqdef[38].debris[6][3] = 1;
    fate_seqdef[38].debris[7][0] = 5; fate_seqdef[38].debris[7][1] = 1; fate_seqdef[38].debris[7][2] = 4; fate_seqdef[38].debris[7][3] = 1;
    fate_seqdef[38].debris[8][0] = 6; fate_seqdef[38].debris[8][1] = 1; fate_seqdef[38].debris[8][2] = 4; fate_seqdef[38].debris[8][3] = 1;
    fate_seqdef[38].debris[9][0] = 7; fate_seqdef[38].debris[9][1] = 1; fate_seqdef[38].debris[9][2] = 4; fate_seqdef[38].debris[9][3] = 1;
    fate_seqdef[38].debris[10][0] = 8; fate_seqdef[38].debris[10][1] = 1; fate_seqdef[38].debris[10][2] = 5; fate_seqdef[38].debris[10][3] = 1;
    fate_seqdef[38].debris[11][0] = 9; fate_seqdef[38].debris[11][1] = 1; fate_seqdef[38].debris[11][2] = 5; fate_seqdef[38].debris[11][3] = 1;
    fate_seqdef[38].sounds[0] = 95; fate_seqdef[38].sounds[1] = 96; fate_seqdef[38].sounds[2] = 97; fate_seqdef[38].sounds[3] = 98;
    fate_seqdef[38].sounds[4] = 95; fate_seqdef[38].sounds[5] = 96; fate_seqdef[38].sounds[6] = 97; fate_seqdef[38].sounds[7] = 98;
    /* Sequence 39. */
    fate_seqdef[39].start = 957; fate_seqdef[39].end = 966; fate_seqdef[39].final = 0; fate_seqdef[39].next = 0;
    fate_seqdef[39].sounds[0] = 95; fate_seqdef[39].sounds[1] = 96; fate_seqdef[39].sounds[2] = 97; fate_seqdef[39].sounds[3] = 98;
    fate_seqdef[39].sounds[4] = 95; fate_seqdef[39].sounds[5] = 96; fate_seqdef[39].sounds[6] = 97; fate_seqdef[39].sounds[7] = 98;
    /* Sequence 40. */
    fate_seqdef[40].start = 917; fate_seqdef[40].end = 926; fate_seqdef[40].final = 0; fate_seqdef[40].next = 0;
    fate_seqdef[40].debris[0][0] = 53; fate_seqdef[40].debris[0][1] = 1; fate_seqdef[40].debris[0][2] = 5; fate_seqdef[40].debris[0][3] = 0;
    fate_seqdef[40].debris[1][0] = 54; fate_seqdef[40].debris[1][1] = 1; fate_seqdef[40].debris[1][2] = 6; fate_seqdef[40].debris[1][3] = 1;
    fate_seqdef[40].debris[2][0] = 55; fate_seqdef[40].debris[2][1] = 1; fate_seqdef[40].debris[2][2] = 6; fate_seqdef[40].debris[2][3] = 0;
    fate_seqdef[40].debris[3][0] = 56; fate_seqdef[40].debris[3][1] = 1; fate_seqdef[40].debris[3][2] = 5; fate_seqdef[40].debris[3][3] = 1;
    fate_seqdef[40].debris[4][0] = 57; fate_seqdef[40].debris[4][1] = 1; fate_seqdef[40].debris[4][2] = 4; fate_seqdef[40].debris[4][3] = 0;
    fate_seqdef[40].debris[5][0] = 56; fate_seqdef[40].debris[5][1] = 1; fate_seqdef[40].debris[5][2] = 5; fate_seqdef[40].debris[5][3] = 0;
    fate_seqdef[40].debris[6][0] = 55; fate_seqdef[40].debris[6][1] = 1; fate_seqdef[40].debris[6][2] = 6; fate_seqdef[40].debris[6][3] = 1;
    fate_seqdef[40].debris[7][0] = 58; fate_seqdef[40].debris[7][1] = 1; fate_seqdef[40].debris[7][2] = 5; fate_seqdef[40].debris[7][3] = 0;
    fate_seqdef[40].debris[8][0] = 53; fate_seqdef[40].debris[8][1] = 1; fate_seqdef[40].debris[8][2] = 5; fate_seqdef[40].debris[8][3] = 1;
    fate_seqdef[40].debris[9][0] = 57; fate_seqdef[40].debris[9][1] = 1; fate_seqdef[40].debris[9][2] = 4; fate_seqdef[40].debris[9][3] = 0;
    fate_seqdef[40].debris[10][0] = 55; fate_seqdef[40].debris[10][1] = 1; fate_seqdef[40].debris[10][2] = 5; fate_seqdef[40].debris[10][3] = 0;
    fate_seqdef[40].debris[11][0] = 56; fate_seqdef[40].debris[11][1] = 1; fate_seqdef[40].debris[11][2] = 5; fate_seqdef[40].debris[11][3] = 0;
    fate_seqdef[40].sounds[0] = 95; fate_seqdef[40].sounds[1] = 96; fate_seqdef[40].sounds[2] = 97; fate_seqdef[40].sounds[3] = 98;
    fate_seqdef[40].sounds[4] = 95; fate_seqdef[40].sounds[5] = 96; fate_seqdef[40].sounds[6] = 97; fate_seqdef[40].sounds[7] = 98;
    /* Sequence 41. */
    fate_seqdef[41].start = 910; fate_seqdef[41].end = 916; fate_seqdef[41].final = 0; fate_seqdef[41].next = 0;
    fate_seqdef[41].debris[0][0] = 53; fate_seqdef[41].debris[0][1] = 1; fate_seqdef[41].debris[0][2] = 5; fate_seqdef[41].debris[0][3] = 1;
    fate_seqdef[41].debris[1][0] = 54; fate_seqdef[41].debris[1][1] = 1; fate_seqdef[41].debris[1][2] = 4; fate_seqdef[41].debris[1][3] = 1;
    fate_seqdef[41].debris[2][0] = 55; fate_seqdef[41].debris[2][1] = 1; fate_seqdef[41].debris[2][2] = 4; fate_seqdef[41].debris[2][3] = 1;
    fate_seqdef[41].debris[3][0] = 56; fate_seqdef[41].debris[3][1] = 1; fate_seqdef[41].debris[3][2] = 5; fate_seqdef[41].debris[3][3] = 1;
    fate_seqdef[41].debris[4][0] = 57; fate_seqdef[41].debris[4][1] = 1; fate_seqdef[41].debris[4][2] = 4; fate_seqdef[41].debris[4][3] = 1;
    fate_seqdef[41].debris[5][0] = 58; fate_seqdef[41].debris[5][1] = 1; fate_seqdef[41].debris[5][2] = 4; fate_seqdef[41].debris[5][3] = 1;
    fate_seqdef[41].debris[6][0] = 56; fate_seqdef[41].debris[6][1] = 1; fate_seqdef[41].debris[6][2] = 5; fate_seqdef[41].debris[6][3] = 1;
    fate_seqdef[41].debris[7][0] = 55; fate_seqdef[41].debris[7][1] = 1; fate_seqdef[41].debris[7][2] = 4; fate_seqdef[41].debris[7][3] = 1;
    fate_seqdef[41].debris[8][0] = 32; fate_seqdef[41].debris[8][1] = 1; fate_seqdef[41].debris[8][2] = 4; fate_seqdef[41].debris[8][3] = 1;
    fate_seqdef[41].debris[9][0] = 33; fate_seqdef[41].debris[9][1] = 1; fate_seqdef[41].debris[9][2] = 4; fate_seqdef[41].debris[9][3] = 1;
    fate_seqdef[41].debris[10][0] = 34; fate_seqdef[41].debris[10][1] = 1; fate_seqdef[41].debris[10][2] = 4; fate_seqdef[41].debris[10][3] = 1;
    fate_seqdef[41].debris[11][0] = 31; fate_seqdef[41].debris[11][1] = 1; fate_seqdef[41].debris[11][2] = 5; fate_seqdef[41].debris[11][3] = 1;
    fate_seqdef[41].sounds[0] = 95; fate_seqdef[41].sounds[1] = 96; fate_seqdef[41].sounds[2] = 97; fate_seqdef[41].sounds[3] = 98;
    fate_seqdef[41].sounds[4] = 95; fate_seqdef[41].sounds[5] = 96; fate_seqdef[41].sounds[6] = 97; fate_seqdef[41].sounds[7] = 98;
    /* Sequence 42. */
    fate_seqdef[42].start = 827; fate_seqdef[42].end = 832; fate_seqdef[42].final = 0; fate_seqdef[42].next = 0;
    fate_seqdef[42].debris[0][0] = 52; fate_seqdef[42].debris[0][1] = 1; fate_seqdef[42].debris[0][2] = 4; fate_seqdef[42].debris[0][3] = 0;
    fate_seqdef[42].debris[1][0] = 53; fate_seqdef[42].debris[1][1] = 0; fate_seqdef[42].debris[1][2] = 6; fate_seqdef[42].debris[1][3] = 0;
    fate_seqdef[42].debris[2][0] = 54; fate_seqdef[42].debris[2][1] = 0; fate_seqdef[42].debris[2][2] = 4; fate_seqdef[42].debris[2][3] = 0;
    fate_seqdef[42].debris[3][0] = 55; fate_seqdef[42].debris[3][1] = 0; fate_seqdef[42].debris[3][2] = 4; fate_seqdef[42].debris[3][3] = 0;
    fate_seqdef[42].debris[4][0] = 56; fate_seqdef[42].debris[4][1] = 0; fate_seqdef[42].debris[4][2] = 3; fate_seqdef[42].debris[4][3] = 0;
    fate_seqdef[42].debris[5][0] = 57; fate_seqdef[42].debris[5][1] = 0; fate_seqdef[42].debris[5][2] = 2; fate_seqdef[42].debris[5][3] = 0;
    fate_seqdef[42].debris[6][0] = 58; fate_seqdef[42].debris[6][1] = 0; fate_seqdef[42].debris[6][2] = 3; fate_seqdef[42].debris[6][3] = 0;
    fate_seqdef[42].debris[7][0] = 52; fate_seqdef[42].debris[7][1] = 1; fate_seqdef[42].debris[7][2] = 4; fate_seqdef[42].debris[7][3] = 0;
    fate_seqdef[42].debris[8][0] = 52; fate_seqdef[42].debris[8][1] = 1; fate_seqdef[42].debris[8][2] = 6; fate_seqdef[42].debris[8][3] = 0;
    fate_seqdef[42].debris[9][0] = 52; fate_seqdef[42].debris[9][1] = 1; fate_seqdef[42].debris[9][2] = 5; fate_seqdef[42].debris[9][3] = 0;
    fate_seqdef[42].sounds[0] = 95; fate_seqdef[42].sounds[1] = 96; fate_seqdef[42].sounds[2] = 97; fate_seqdef[42].sounds[3] = 98;
    fate_seqdef[42].sounds[4] = 95; fate_seqdef[42].sounds[5] = 96; fate_seqdef[42].sounds[6] = 97; fate_seqdef[42].sounds[7] = 98;
    /* Sequence 43. */
    fate_seqdef[43].start = 886; fate_seqdef[43].end = 890; fate_seqdef[43].final = 890; fate_seqdef[43].next = 43;
    /* Sequence 44. */
    fate_seqdef[44].start = 942; fate_seqdef[44].end = 944; fate_seqdef[44].final = 944; fate_seqdef[44].next = 44;
    /* Sequence 45. */
    fate_seqdef[45].start = 945; fate_seqdef[45].end = 947; fate_seqdef[45].final = 947; fate_seqdef[45].next = 45;
    /* Sequence 46. */
    fate_seqdef[46].start = 2662; fate_seqdef[46].end = 2670; fate_seqdef[46].final = 2671; fate_seqdef[46].next = 47;
    fate_seqdef[46].sounds[0] = 89; fate_seqdef[46].sounds[1] = 90; fate_seqdef[46].sounds[2] = 91; fate_seqdef[46].sounds[3] = 92;
    fate_seqdef[46].sounds[4] = 89; fate_seqdef[46].sounds[5] = 90; fate_seqdef[46].sounds[6] = 91; fate_seqdef[46].sounds[7] = 92;
    /* Sequence 47. */
    fate_seqdef[47].start = 2662; fate_seqdef[47].end = 2670; fate_seqdef[47].final = 2671; fate_seqdef[47].next = 47;
    /* Sequence 48. */
    fate_seqdef[48].start = 866; fate_seqdef[48].end = 869; fate_seqdef[48].final = 0; fate_seqdef[48].next = 0;
    fate_seqdef[48].sounds[0] = 80; fate_seqdef[48].sounds[1] = 80; fate_seqdef[48].sounds[2] = 80; fate_seqdef[48].sounds[3] = 80;
    fate_seqdef[48].sounds[4] = 80; fate_seqdef[48].sounds[5] = 80; fate_seqdef[48].sounds[6] = 80; fate_seqdef[48].sounds[7] = 80;
    /* Sequence 49. */
    fate_seqdef[49].start = 1200; fate_seqdef[49].end = 1205; fate_seqdef[49].final = 1206; fate_seqdef[49].next = 0;
    fate_seqdef[49].debris[0][0] = 75; fate_seqdef[49].debris[0][1] = 1; fate_seqdef[49].debris[0][2] = 4; fate_seqdef[49].debris[0][3] = 0;
    fate_seqdef[49].debris[1][0] = 76; fate_seqdef[49].debris[1][1] = 1; fate_seqdef[49].debris[1][2] = 3; fate_seqdef[49].debris[1][3] = 0;
    fate_seqdef[49].debris[2][0] = 77; fate_seqdef[49].debris[2][1] = 1; fate_seqdef[49].debris[2][2] = 3; fate_seqdef[49].debris[2][3] = 0;
    fate_seqdef[49].debris[3][0] = 78; fate_seqdef[49].debris[3][1] = 1; fate_seqdef[49].debris[3][2] = 3; fate_seqdef[49].debris[3][3] = 0;
    fate_seqdef[49].debris[4][0] = 75; fate_seqdef[49].debris[4][1] = 1; fate_seqdef[49].debris[4][2] = 3; fate_seqdef[49].debris[4][3] = 0;
    fate_seqdef[49].debris[5][0] = 76; fate_seqdef[49].debris[5][1] = 1; fate_seqdef[49].debris[5][2] = 3; fate_seqdef[49].debris[5][3] = 0;
    fate_seqdef[49].debris[6][0] = 77; fate_seqdef[49].debris[6][1] = 1; fate_seqdef[49].debris[6][2] = 3; fate_seqdef[49].debris[6][3] = 0;
    fate_seqdef[49].debris[7][0] = 78; fate_seqdef[49].debris[7][1] = 1; fate_seqdef[49].debris[7][2] = 3; fate_seqdef[49].debris[7][3] = 0;
    fate_seqdef[49].debris[8][0] = 75; fate_seqdef[49].debris[8][1] = 1; fate_seqdef[49].debris[8][2] = 3; fate_seqdef[49].debris[8][3] = 0;
    fate_seqdef[49].debris[9][0] = 76; fate_seqdef[49].debris[9][1] = 1; fate_seqdef[49].debris[9][2] = 3; fate_seqdef[49].debris[9][3] = 0;
    fate_seqdef[49].debris[10][0] = 77; fate_seqdef[49].debris[10][1] = 1; fate_seqdef[49].debris[10][2] = 3; fate_seqdef[49].debris[10][3] = 0;
    fate_seqdef[49].debris[11][0] = 78; fate_seqdef[49].debris[11][1] = 1; fate_seqdef[49].debris[11][2] = 3; fate_seqdef[49].debris[11][3] = 0;
    fate_seqdef[49].sounds[0] = 95; fate_seqdef[49].sounds[1] = 96; fate_seqdef[49].sounds[2] = 97; fate_seqdef[49].sounds[3] = 98;
    fate_seqdef[49].sounds[4] = 95; fate_seqdef[49].sounds[5] = 96; fate_seqdef[49].sounds[6] = 97; fate_seqdef[49].sounds[7] = 98;
    /* Sequence 50: barrel sequence. */
    fate_seqdef[50].start = 1014; fate_seqdef[50].end = 1019; fate_seqdef[50].final = 0; fate_seqdef[50].next = 0;
    fate_seqdef[50].debris[0][0] = 59; fate_seqdef[50].debris[0][1] = 1; fate_seqdef[50].debris[0][2] = 4; fate_seqdef[50].debris[0][3] = 0;
    fate_seqdef[50].debris[1][0] = 60; fate_seqdef[50].debris[1][1] = 2; fate_seqdef[50].debris[1][2] = 3; fate_seqdef[50].debris[1][3] = 0;
    fate_seqdef[50].debris[2][0] = 61; fate_seqdef[50].debris[2][1] = 2; fate_seqdef[50].debris[2][2] = 5; fate_seqdef[50].debris[2][3] = 0;
    fate_seqdef[50].debris[3][0] = 62; fate_seqdef[50].debris[3][1] = 2; fate_seqdef[50].debris[3][2] = 3; fate_seqdef[50].debris[3][3] = 0;
    fate_seqdef[50].debris[4][0] = 63; fate_seqdef[50].debris[4][1] = 2; fate_seqdef[50].debris[4][2] = 2; fate_seqdef[50].debris[4][3] = 0;
    fate_seqdef[50].debris[5][0] = 64; fate_seqdef[50].debris[5][1] = 2; fate_seqdef[50].debris[5][2] = 4; fate_seqdef[50].debris[5][3] = 0;
    fate_seqdef[50].debris[6][0] = 65; fate_seqdef[50].debris[6][1] = 2; fate_seqdef[50].debris[6][2] = 4; fate_seqdef[50].debris[6][3] = 0;
    fate_seqdef[50].debris[7][0] = 62; fate_seqdef[50].debris[7][1] = 2; fate_seqdef[50].debris[7][2] = 3; fate_seqdef[50].debris[7][3] = 0;
    fate_seqdef[50].debris[8][0] = 63; fate_seqdef[50].debris[8][1] = 2; fate_seqdef[50].debris[8][2] = 2; fate_seqdef[50].debris[8][3] = 0;
    fate_seqdef[50].debris[9][0] = 64; fate_seqdef[50].debris[9][1] = 2; fate_seqdef[50].debris[9][2] = 4; fate_seqdef[50].debris[9][3] = 0;
    fate_seqdef[50].debris[10][0] = 72; fate_seqdef[50].debris[10][1] = 0; fate_seqdef[50].debris[10][2] = 2; fate_seqdef[50].debris[10][3] = 0;
    fate_seqdef[50].debris[11][0] = 73; fate_seqdef[50].debris[11][1] = 0; fate_seqdef[50].debris[11][2] = 2; fate_seqdef[50].debris[11][3] = 0;
    fate_seqdef[50].sounds[0] = 103; fate_seqdef[50].sounds[1] = 104; fate_seqdef[50].sounds[2] = 103; fate_seqdef[50].sounds[3] = 104;
    fate_seqdef[50].sounds[4] = 103; fate_seqdef[50].sounds[5] = 104; fate_seqdef[50].sounds[6] = 103; fate_seqdef[50].sounds[7] = 104;
    /* Sequence 51. */
    fate_seqdef[51].start = 1008; fate_seqdef[51].end = 1013; fate_seqdef[51].final = 1013; fate_seqdef[51].next = 51;
    /* Sequence 52. */
    fate_seqdef[52].start = 358; fate_seqdef[52].end = 361; fate_seqdef[52].final = 361; fate_seqdef[52].next = 0;
    /* Sequence 53. */
    fate_seqdef[53].start = 1014; fate_seqdef[53].end = 1019; fate_seqdef[53].final = 0; fate_seqdef[53].next = 0;
    fate_seqdef[53].debris[0][0] = 59; fate_seqdef[53].debris[0][1] = 1; fate_seqdef[53].debris[0][2] = 4; fate_seqdef[53].debris[0][3] = 0;
    fate_seqdef[53].debris[1][0] = 60; fate_seqdef[53].debris[1][1] = 2; fate_seqdef[53].debris[1][2] = 3; fate_seqdef[53].debris[1][3] = 0;
    fate_seqdef[53].debris[2][0] = 61; fate_seqdef[53].debris[2][1] = 2; fate_seqdef[53].debris[2][2] = 5; fate_seqdef[53].debris[2][3] = 0;
    fate_seqdef[53].debris[3][0] = 62; fate_seqdef[53].debris[3][1] = 2; fate_seqdef[53].debris[3][2] = 3; fate_seqdef[53].debris[3][3] = 0;
    fate_seqdef[53].debris[4][0] = 63; fate_seqdef[53].debris[4][1] = 2; fate_seqdef[53].debris[4][2] = 2; fate_seqdef[53].debris[4][3] = 0;
    fate_seqdef[53].debris[5][0] = 64; fate_seqdef[53].debris[5][1] = 2; fate_seqdef[53].debris[5][2] = 4; fate_seqdef[53].debris[5][3] = 0;
    fate_seqdef[53].debris[6][0] = 65; fate_seqdef[53].debris[6][1] = 2; fate_seqdef[53].debris[6][2] = 4; fate_seqdef[53].debris[6][3] = 0;
    fate_seqdef[53].debris[7][0] = 62; fate_seqdef[53].debris[7][1] = 2; fate_seqdef[53].debris[7][2] = 3; fate_seqdef[53].debris[7][3] = 0;
    fate_seqdef[53].debris[8][0] = 63; fate_seqdef[53].debris[8][1] = 2; fate_seqdef[53].debris[8][2] = 2; fate_seqdef[53].debris[8][3] = 0;
    fate_seqdef[53].debris[9][0] = 64; fate_seqdef[53].debris[9][1] = 2; fate_seqdef[53].debris[9][2] = 4; fate_seqdef[53].debris[9][3] = 0;
    fate_seqdef[53].debris[10][0] = 65; fate_seqdef[53].debris[10][1] = 1; fate_seqdef[53].debris[10][2] = 2; fate_seqdef[53].debris[10][3] = 0;
    fate_seqdef[53].debris[11][0] = 74; fate_seqdef[53].debris[11][1] = 0; fate_seqdef[53].debris[11][2] = 2; fate_seqdef[53].debris[11][3] = 0;
    fate_seqdef[53].sounds[0] = 103; fate_seqdef[53].sounds[1] = 104; fate_seqdef[53].sounds[2] = 103; fate_seqdef[53].sounds[3] = 104;
    fate_seqdef[53].sounds[4] = 103; fate_seqdef[53].sounds[5] = 104; fate_seqdef[53].sounds[6] = 103; fate_seqdef[53].sounds[7] = 104;
    /* Sequence 54. */
    fate_seqdef[54].start = 2552; fate_seqdef[54].end = 2560; fate_seqdef[54].final = 2561; fate_seqdef[54].next = 6;
    fate_seqdef[54].debris[0][0] = 37; fate_seqdef[54].debris[0][1] = 1; fate_seqdef[54].debris[0][2] = 5; fate_seqdef[54].debris[0][3] = 0;
    fate_seqdef[54].debris[1][0] = 88; fate_seqdef[54].debris[1][1] = 0; fate_seqdef[54].debris[1][2] = 3; fate_seqdef[54].debris[1][3] = 0;
    fate_seqdef[54].debris[2][0] = 88; fate_seqdef[54].debris[2][1] = 1; fate_seqdef[54].debris[2][2] = 4; fate_seqdef[54].debris[2][3] = 0;
    fate_seqdef[54].debris[3][0] = 88; fate_seqdef[54].debris[3][1] = 1; fate_seqdef[54].debris[3][2] = 5; fate_seqdef[54].debris[3][3] = 0;
    fate_seqdef[54].debris[4][0] = 88; fate_seqdef[54].debris[4][1] = 1; fate_seqdef[54].debris[4][2] = 4; fate_seqdef[54].debris[4][3] = 0;
    fate_seqdef[54].debris[5][0] = 88; fate_seqdef[54].debris[5][1] = 1; fate_seqdef[54].debris[5][2] = 4; fate_seqdef[54].debris[5][3] = 0;
    fate_seqdef[54].debris[6][0] = 88; fate_seqdef[54].debris[6][1] = 1; fate_seqdef[54].debris[6][2] = 5; fate_seqdef[54].debris[6][3] = 0;
    fate_seqdef[54].debris[7][0] = 88; fate_seqdef[54].debris[7][1] = 1; fate_seqdef[54].debris[7][2] = 5; fate_seqdef[54].debris[7][3] = 0;
    fate_seqdef[54].debris[8][0] = 88; fate_seqdef[54].debris[8][1] = 1; fate_seqdef[54].debris[8][2] = 3; fate_seqdef[54].debris[8][3] = 0;
    fate_seqdef[54].sounds[0] = 60; fate_seqdef[54].sounds[1] = 61; fate_seqdef[54].sounds[2] = 62; fate_seqdef[54].sounds[3] = 63;
    fate_seqdef[54].sounds[4] = 60; fate_seqdef[54].sounds[5] = 61; fate_seqdef[54].sounds[6] = 62; fate_seqdef[54].sounds[7] = 63;
    /* Sequence 55: barrel sequence. */
    fate_seqdef[55].start = 1014; fate_seqdef[55].end = 1019; fate_seqdef[55].final = 0; fate_seqdef[55].next = 0;
    fate_seqdef[55].debris[0][0] = 59; fate_seqdef[55].debris[0][1] = 1; fate_seqdef[55].debris[0][2] = 4; fate_seqdef[55].debris[0][3] = 0;
    fate_seqdef[55].debris[1][0] = 60; fate_seqdef[55].debris[1][1] = 2; fate_seqdef[55].debris[1][2] = 3; fate_seqdef[55].debris[1][3] = 0;
    fate_seqdef[55].debris[2][0] = 61; fate_seqdef[55].debris[2][1] = 2; fate_seqdef[55].debris[2][2] = 5; fate_seqdef[55].debris[2][3] = 0;
    fate_seqdef[55].debris[3][0] = 62; fate_seqdef[55].debris[3][1] = 2; fate_seqdef[55].debris[3][2] = 3; fate_seqdef[55].debris[3][3] = 0;
    fate_seqdef[55].debris[4][0] = 63; fate_seqdef[55].debris[4][1] = 2; fate_seqdef[55].debris[4][2] = 2; fate_seqdef[55].debris[4][3] = 0;
    fate_seqdef[55].debris[5][0] = 64; fate_seqdef[55].debris[5][1] = 2; fate_seqdef[55].debris[5][2] = 4; fate_seqdef[55].debris[5][3] = 0;
    fate_seqdef[55].debris[6][0] = 65; fate_seqdef[55].debris[6][1] = 2; fate_seqdef[55].debris[6][2] = 4; fate_seqdef[55].debris[6][3] = 0;
    fate_seqdef[55].debris[7][0] = 62; fate_seqdef[55].debris[7][1] = 2; fate_seqdef[55].debris[7][2] = 3; fate_seqdef[55].debris[7][3] = 0;
    fate_seqdef[55].debris[8][0] = 63; fate_seqdef[55].debris[8][1] = 2; fate_seqdef[55].debris[8][2] = 2; fate_seqdef[55].debris[8][3] = 0;
    fate_seqdef[55].debris[9][0] = 64; fate_seqdef[55].debris[9][1] = 2; fate_seqdef[55].debris[9][2] = 4; fate_seqdef[55].debris[9][3] = 0;
    fate_seqdef[55].debris[10][0] = 65; fate_seqdef[55].debris[10][1] = 1; fate_seqdef[55].debris[10][2] = 2; fate_seqdef[55].debris[10][3] = 0;
    fate_seqdef[55].debris[11][0] = 62; fate_seqdef[55].debris[11][1] = 1; fate_seqdef[55].debris[11][2] = 3; fate_seqdef[55].debris[11][3] = 0;
    fate_seqdef[55].sounds[0] = 103; fate_seqdef[55].sounds[1] = 104; fate_seqdef[55].sounds[2] = 103; fate_seqdef[55].sounds[3] = 104;
    fate_seqdef[55].sounds[4] = 103; fate_seqdef[55].sounds[5] = 104; fate_seqdef[55].sounds[6] = 103; fate_seqdef[55].sounds[7] = 104;
    /* Sequence 56. */
    fate_seqdef[56].start = 1213; fate_seqdef[56].end = 1218; fate_seqdef[56].final = 863; fate_seqdef[56].next = 0;
    fate_seqdef[56].debris[0][0] = 75; fate_seqdef[56].debris[0][1] = 1; fate_seqdef[56].debris[0][2] = 4; fate_seqdef[56].debris[0][3] = 0;
    fate_seqdef[56].debris[1][0] = 76; fate_seqdef[56].debris[1][1] = 1; fate_seqdef[56].debris[1][2] = 3; fate_seqdef[56].debris[1][3] = 0;
    fate_seqdef[56].debris[2][0] = 77; fate_seqdef[56].debris[2][1] = 1; fate_seqdef[56].debris[2][2] = 3; fate_seqdef[56].debris[2][3] = 0;
    fate_seqdef[56].debris[3][0] = 78; fate_seqdef[56].debris[3][1] = 1; fate_seqdef[56].debris[3][2] = 3; fate_seqdef[56].debris[3][3] = 0;
    fate_seqdef[56].debris[4][0] = 75; fate_seqdef[56].debris[4][1] = 1; fate_seqdef[56].debris[4][2] = 3; fate_seqdef[56].debris[4][3] = 0;
    fate_seqdef[56].debris[5][0] = 76; fate_seqdef[56].debris[5][1] = 1; fate_seqdef[56].debris[5][2] = 3; fate_seqdef[56].debris[5][3] = 0;
    fate_seqdef[56].debris[6][0] = 77; fate_seqdef[56].debris[6][1] = 1; fate_seqdef[56].debris[6][2] = 3; fate_seqdef[56].debris[6][3] = 0;
    fate_seqdef[56].debris[7][0] = 78; fate_seqdef[56].debris[7][1] = 1; fate_seqdef[56].debris[7][2] = 3; fate_seqdef[56].debris[7][3] = 0;
    fate_seqdef[56].debris[8][0] = 75; fate_seqdef[56].debris[8][1] = 1; fate_seqdef[56].debris[8][2] = 3; fate_seqdef[56].debris[8][3] = 0;
    fate_seqdef[56].debris[9][0] = 76; fate_seqdef[56].debris[9][1] = 1; fate_seqdef[56].debris[9][2] = 3; fate_seqdef[56].debris[9][3] = 0;
    fate_seqdef[56].debris[10][0] = 77; fate_seqdef[56].debris[10][1] = 1; fate_seqdef[56].debris[10][2] = 3; fate_seqdef[56].debris[10][3] = 0;
    fate_seqdef[56].debris[11][0] = 78; fate_seqdef[56].debris[11][1] = 1; fate_seqdef[56].debris[11][2] = 3; fate_seqdef[56].debris[11][3] = 0;
    fate_seqdef[56].sounds[0] = 95; fate_seqdef[56].sounds[1] = 96; fate_seqdef[56].sounds[2] = 97; fate_seqdef[56].sounds[3] = 98;
    fate_seqdef[56].sounds[4] = 95; fate_seqdef[56].sounds[5] = 96; fate_seqdef[56].sounds[6] = 97; fate_seqdef[56].sounds[7] = 98;
    /* Sequence 57. */
    fate_seqdef[57].start = 1219; fate_seqdef[57].end = 1219; fate_seqdef[57].final = 1219; fate_seqdef[57].next = 59;
    fate_seqdef[57].debris[0][0] = 79; fate_seqdef[57].debris[0][1] = 3; fate_seqdef[57].debris[0][2] = 6; fate_seqdef[57].debris[0][3] = 0;
    fate_seqdef[57].debris[1][0] = 80; fate_seqdef[57].debris[1][1] = 2; fate_seqdef[57].debris[1][2] = 5; fate_seqdef[57].debris[1][3] = 0;
    fate_seqdef[57].debris[2][0] = 81; fate_seqdef[57].debris[2][1] = 3; fate_seqdef[57].debris[2][2] = 5; fate_seqdef[57].debris[2][3] = 1;
    fate_seqdef[57].debris[3][0] = 79; fate_seqdef[57].debris[3][1] = 2; fate_seqdef[57].debris[3][2] = 5; fate_seqdef[57].debris[3][3] = 1;
    fate_seqdef[57].debris[4][0] = 80; fate_seqdef[57].debris[4][1] = 4; fate_seqdef[57].debris[4][2] = 6; fate_seqdef[57].debris[4][3] = 0;
    fate_seqdef[57].debris[5][0] = 81; fate_seqdef[57].debris[5][1] = 3; fate_seqdef[57].debris[5][2] = 5; fate_seqdef[57].debris[5][3] = 1;
    fate_seqdef[57].debris[6][0] = 79; fate_seqdef[57].debris[6][1] = 3; fate_seqdef[57].debris[6][2] = 6; fate_seqdef[57].debris[6][3] = 0;
    fate_seqdef[57].debris[7][0] = 80; fate_seqdef[57].debris[7][1] = 4; fate_seqdef[57].debris[7][2] = 5; fate_seqdef[57].debris[7][3] = 1;
    fate_seqdef[57].debris[8][0] = 81; fate_seqdef[57].debris[8][1] = 2; fate_seqdef[57].debris[8][2] = 6; fate_seqdef[57].debris[8][3] = 0;
    fate_seqdef[57].debris[9][0] = 80; fate_seqdef[57].debris[9][1] = 3; fate_seqdef[57].debris[9][2] = 5; fate_seqdef[57].debris[9][3] = 1;
    fate_seqdef[57].sounds[0] = 100; fate_seqdef[57].sounds[1] = 101; fate_seqdef[57].sounds[2] = 102; fate_seqdef[57].sounds[3] = 100;
    fate_seqdef[57].sounds[4] = 101; fate_seqdef[57].sounds[5] = 102; fate_seqdef[57].sounds[6] = 100; fate_seqdef[57].sounds[7] = 101;
    /* Sequence 58. */
    fate_seqdef[58].start = 1233; fate_seqdef[58].end = 1236; fate_seqdef[58].final = 1236; fate_seqdef[58].next = 58;
    /* Sequence 59. */
    fate_seqdef[59].start = 1220; fate_seqdef[59].end = 1220; fate_seqdef[59].final = 1220; fate_seqdef[59].next = 0;
    fate_seqdef[59].sounds[0] = 100; fate_seqdef[59].sounds[1] = 101; fate_seqdef[59].sounds[2] = 102; fate_seqdef[59].sounds[3] = 100;
    fate_seqdef[59].sounds[4] = 101; fate_seqdef[59].sounds[5] = 102; fate_seqdef[59].sounds[6] = 100; fate_seqdef[59].sounds[7] = 101;
    /* Sequence 60. */
    fate_seqdef[60].start = 974; fate_seqdef[60].end = 977; fate_seqdef[60].final = 977; fate_seqdef[60].next = 0;
    /* Sequence 61: grate sequence. */
    fate_seqdef[61].start = 1408; fate_seqdef[61].end = 1408; fate_seqdef[61].final = 0; fate_seqdef[61].next = 0;
    fate_seqdef[61].debris[0][0] = 62; fate_seqdef[61].debris[0][1] = 1; fate_seqdef[61].debris[0][2] = 3; fate_seqdef[61].debris[0][3] = 0;
    fate_seqdef[61].debris[1][0] = 63; fate_seqdef[61].debris[1][1] = 1; fate_seqdef[61].debris[1][2] = 3; fate_seqdef[61].debris[1][3] = 0;
    fate_seqdef[61].debris[2][0] = 64; fate_seqdef[61].debris[2][1] = 1; fate_seqdef[61].debris[2][2] = 3; fate_seqdef[61].debris[2][3] = 0;
    fate_seqdef[61].debris[3][0] = 65; fate_seqdef[61].debris[3][1] = 1; fate_seqdef[61].debris[3][2] = 3; fate_seqdef[61].debris[3][3] = 0;
    fate_seqdef[61].debris[4][0] = 62; fate_seqdef[61].debris[4][1] = 1; fate_seqdef[61].debris[4][2] = 3; fate_seqdef[61].debris[4][3] = 0;
    fate_seqdef[61].debris[5][0] = 63; fate_seqdef[61].debris[5][1] = 1; fate_seqdef[61].debris[5][2] = 3; fate_seqdef[61].debris[5][3] = 0;
    fate_seqdef[61].sounds[0] = 103; fate_seqdef[61].sounds[1] = 104; fate_seqdef[61].sounds[2] = 103; fate_seqdef[61].sounds[3] = 104;
    fate_seqdef[61].sounds[4] = 103; fate_seqdef[61].sounds[5] = 104; fate_seqdef[61].sounds[6] = 103; fate_seqdef[61].sounds[7] = 104;
    /* Sequence 62. */
    fate_seqdef[62].start = 1426; fate_seqdef[62].end = 1431; fate_seqdef[62].final = 187; fate_seqdef[62].next = 62;
    /* Sequence 63. */
    fate_seqdef[63].start = 1419; fate_seqdef[63].end = 1422; fate_seqdef[63].final = 1387; fate_seqdef[63].next = 63;
    /* Sequence 64. */
    fate_seqdef[64].start = 1237; fate_seqdef[64].end = 1237; fate_seqdef[64].final = 1237; fate_seqdef[64].next = 0;
    fate_seqdef[64].debris[0][0] = 82; fate_seqdef[64].debris[0][1] = 1; fate_seqdef[64].debris[0][2] = 3; fate_seqdef[64].debris[0][3] = 1;
    fate_seqdef[64].debris[1][0] = 82; fate_seqdef[64].debris[1][1] = 1; fate_seqdef[64].debris[1][2] = 3; fate_seqdef[64].debris[1][3] = 1;
    fate_seqdef[64].debris[2][0] = 82; fate_seqdef[64].debris[2][1] = 1; fate_seqdef[64].debris[2][2] = 3; fate_seqdef[64].debris[2][3] = 1;
    fate_seqdef[64].sounds[0] = 103; fate_seqdef[64].sounds[1] = 104; fate_seqdef[64].sounds[2] = 103; fate_seqdef[64].sounds[3] = 104;
    fate_seqdef[64].sounds[4] = 103; fate_seqdef[64].sounds[5] = 104; fate_seqdef[64].sounds[6] = 103; fate_seqdef[64].sounds[7] = 104;
    /* Sequence 65. */
    fate_seqdef[65].start = 364; fate_seqdef[65].end = 364; fate_seqdef[65].final = 364; fate_seqdef[65].next = 0;
    fate_seqdef[65].debris[0][0] = 84; fate_seqdef[65].debris[0][1] = 1; fate_seqdef[65].debris[0][2] = 4; fate_seqdef[65].debris[0][3] = 0;
    fate_seqdef[65].debris[1][0] = 85; fate_seqdef[65].debris[1][1] = 1; fate_seqdef[65].debris[1][2] = 4; fate_seqdef[65].debris[1][3] = 0;
    fate_seqdef[65].debris[2][0] = 86; fate_seqdef[65].debris[2][1] = 1; fate_seqdef[65].debris[2][2] = 4; fate_seqdef[65].debris[2][3] = 0;
    fate_seqdef[65].debris[3][0] = 87; fate_seqdef[65].debris[3][1] = 1; fate_seqdef[65].debris[3][2] = 4; fate_seqdef[65].debris[3][3] = 0;
    fate_seqdef[65].debris[4][0] = 71; fate_seqdef[65].debris[4][1] = 1; fate_seqdef[65].debris[4][2] = 3; fate_seqdef[65].debris[4][3] = 0;
    fate_seqdef[65].debris[5][0] = 71; fate_seqdef[65].debris[5][1] = 1; fate_seqdef[65].debris[5][2] = 3; fate_seqdef[65].debris[5][3] = 0;
    fate_seqdef[65].debris[6][0] = 71; fate_seqdef[65].debris[6][1] = 1; fate_seqdef[65].debris[6][2] = 4; fate_seqdef[65].debris[6][3] = 0;
    fate_seqdef[65].debris[7][0] = 71; fate_seqdef[65].debris[7][1] = 2; fate_seqdef[65].debris[7][2] = 5; fate_seqdef[65].debris[7][3] = 0;
    fate_seqdef[65].debris[8][0] = 71; fate_seqdef[65].debris[8][1] = 1; fate_seqdef[65].debris[8][2] = 4; fate_seqdef[65].debris[8][3] = 0;
    /* Sequence 66. */
    fate_seqdef[66].start = 807; fate_seqdef[66].end = 810; fate_seqdef[66].final = 0; fate_seqdef[66].next = 0;
    fate_seqdef[66].sounds[0] = 163; fate_seqdef[66].sounds[1] = 163; fate_seqdef[66].sounds[2] = 163; fate_seqdef[66].sounds[3] = 163;
    fate_seqdef[66].sounds[4] = 163; fate_seqdef[66].sounds[5] = 163; fate_seqdef[66].sounds[6] = 163; fate_seqdef[66].sounds[7] = 163;
    /* Sequence 67. */
    fate_seqdef[67].start = 1509; fate_seqdef[67].end = 1509; fate_seqdef[67].final = 1509; fate_seqdef[67].next = 67;
    fate_seqdef[67].debris[0][0] = 42; fate_seqdef[67].debris[0][1] = 0; fate_seqdef[67].debris[0][2] = 5; fate_seqdef[67].debris[0][3] = 1;
    fate_seqdef[67].debris[1][0] = 42; fate_seqdef[67].debris[1][1] = 0; fate_seqdef[67].debris[1][2] = 5; fate_seqdef[67].debris[1][3] = 1;
    fate_seqdef[67].debris[2][0] = 42; fate_seqdef[67].debris[2][1] = 0; fate_seqdef[67].debris[2][2] = 5; fate_seqdef[67].debris[2][3] = 1;
    fate_seqdef[67].debris[3][0] = 42; fate_seqdef[67].debris[3][1] = 0; fate_seqdef[67].debris[3][2] = 5; fate_seqdef[67].debris[3][3] = 1;
    fate_seqdef[67].debris[4][0] = 42; fate_seqdef[67].debris[4][1] = 0; fate_seqdef[67].debris[4][2] = 5; fate_seqdef[67].debris[4][3] = 1;
    fate_seqdef[67].debris[5][0] = 42; fate_seqdef[67].debris[5][1] = 0; fate_seqdef[67].debris[5][2] = 5; fate_seqdef[67].debris[5][3] = 1;
    fate_seqdef[67].debris[6][0] = 42; fate_seqdef[67].debris[6][1] = 0; fate_seqdef[67].debris[6][2] = 5; fate_seqdef[67].debris[6][3] = 1;
    fate_seqdef[67].debris[7][0] = 42; fate_seqdef[67].debris[7][1] = 0; fate_seqdef[67].debris[7][2] = 5; fate_seqdef[67].debris[7][3] = 1;
    fate_seqdef[67].debris[8][0] = 42; fate_seqdef[67].debris[8][1] = 0; fate_seqdef[67].debris[8][2] = 5; fate_seqdef[67].debris[8][3] = 1;
    fate_seqdef[67].debris[9][0] = 42; fate_seqdef[67].debris[9][1] = 0; fate_seqdef[67].debris[9][2] = 5; fate_seqdef[67].debris[9][3] = 1;
    /* Sequence 68. */
    fate_seqdef[68].start = 1255; fate_seqdef[68].end = 1259; fate_seqdef[68].final = 0; fate_seqdef[68].next = 0;
    fate_seqdef[68].sounds[0] = 119; fate_seqdef[68].sounds[1] = 119; fate_seqdef[68].sounds[2] = 119; fate_seqdef[68].sounds[3] = 119;
    fate_seqdef[68].sounds[4] = 123; fate_seqdef[68].sounds[5] = 123; fate_seqdef[68].sounds[6] = 123; fate_seqdef[68].sounds[7] = 123;
    /* Sequence 69. */
    fate_seqdef[69].start = 2288; fate_seqdef[69].end = 2292; fate_seqdef[69].final = 2292; fate_seqdef[69].next = 69;
    /* Sequence 70. */
    fate_seqdef[70].start = 2552; fate_seqdef[70].end = 2560; fate_seqdef[70].final = 2561; fate_seqdef[70].next = 6;
    fate_seqdef[70].debris[0][0] = 88; fate_seqdef[70].debris[0][1] = 0; fate_seqdef[70].debris[0][2] = 3; fate_seqdef[70].debris[0][3] = 0;
    fate_seqdef[70].debris[1][0] = 88; fate_seqdef[70].debris[1][1] = 1; fate_seqdef[70].debris[1][2] = 3; fate_seqdef[70].debris[1][3] = 0;
    fate_seqdef[70].debris[2][0] = 88; fate_seqdef[70].debris[2][1] = 1; fate_seqdef[70].debris[2][2] = 4; fate_seqdef[70].debris[2][3] = 0;
    fate_seqdef[70].debris[3][0] = 88; fate_seqdef[70].debris[3][1] = 1; fate_seqdef[70].debris[3][2] = 5; fate_seqdef[70].debris[3][3] = 0;
    fate_seqdef[70].debris[4][0] = 88; fate_seqdef[70].debris[4][1] = 1; fate_seqdef[70].debris[4][2] = 4; fate_seqdef[70].debris[4][3] = 0;
    fate_seqdef[70].debris[5][0] = 88; fate_seqdef[70].debris[5][1] = 1; fate_seqdef[70].debris[5][2] = 4; fate_seqdef[70].debris[5][3] = 0;
    fate_seqdef[70].debris[6][0] = 88; fate_seqdef[70].debris[6][1] = 1; fate_seqdef[70].debris[6][2] = 5; fate_seqdef[70].debris[6][3] = 0;
    fate_seqdef[70].debris[7][0] = 88; fate_seqdef[70].debris[7][1] = 1; fate_seqdef[70].debris[7][2] = 5; fate_seqdef[70].debris[7][3] = 0;
    fate_seqdef[70].sounds[0] = 60; fate_seqdef[70].sounds[1] = 61; fate_seqdef[70].sounds[2] = 62; fate_seqdef[70].sounds[3] = 63;
    fate_seqdef[70].sounds[4] = 60; fate_seqdef[70].sounds[5] = 61; fate_seqdef[70].sounds[6] = 62; fate_seqdef[70].sounds[7] = 63;
    /* Sequence 71. */
    fate_seqdef[71].start = 1450; fate_seqdef[71].end = 1450; fate_seqdef[71].final = 1450; fate_seqdef[71].next = 0;
    /* Sequence 72. */
    fate_seqdef[72].start = 1449; fate_seqdef[72].end = 1449; fate_seqdef[72].final = 1449; fate_seqdef[72].next = 0;
    /* Sequence 73. */
    fate_seqdef[73].start = 1437; fate_seqdef[73].end = 1437; fate_seqdef[73].final = 1437; fate_seqdef[73].next = 0;
}

/* Debris / spawn templates: generated from Fate-RE interaction_sprite_templates.asm
 * (FATE.EXE DS:0x2bf6, 89 entries).  Field order matches FateSpriteTemplate;
 * the original always sets owner = -1, and the final "type" column is unused. */
const FateSpriteTemplate fate_templates[FATE_NUMTEMPLATES] =
{
    { 0x0181, -21, 0, 16, 28, 25, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0x0181, 0, 0, 32, 17, 17, 0, 0, 601, 1536, 0, 0, 0, 0, 0, 0, 0 },
    { 0x0181, 0, 0, 32, 12, 12, 0, 0, 602, 1536, 0, 0, 0, 0, 0, 0, 0 },
    { 0x0080, -21, 0, 16, 10, 10, 0, 0, 968, 1536, 0, 0, 0, 0, 10084, 0, 0 },
    { 0x0080, -4, 0, 3, 15, 13, 0, 0, 347, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0x0080, -4, 0, 3, 15, 13, 0, 0, 348, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0x0080, -4, 0, 3, 15, 13, 0, 0, 349, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0x0080, -4, 0, 3, 15, 13, 0, 0, 350, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0x0080, -4, 0, 3, 15, 13, 0, 0, 351, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0x0080, -4, 0, 3, 15, 13, 0, 0, 352, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0x0080, -4, 0, 3, 15, 13, 0, 0, 353, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0x0080, -4, 0, 3, 15, 13, 0, 0, 354, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0x0181, -4, 0, 16, 12, 12, 0, 0, 604, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0x0181, -4, 0, 16, 17, 17, 0, 0, 610, 0, 0, 0, 0, 0, 3840, 515, 0 },
    { 0x0181, -4, 0, 16, 15, 13, 0, 0, 394, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0x0181, -4, 0, 16, 15, 13, 0, 0, 396, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0x0181, -4, 0, 16, 15, 13, 0, 0, 395, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0x0181, -4, 0, 16, 15, 13, 0, 0, 399, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0x0181, -4, 0, 16, 15, 13, 0, 0, 402, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0x0181, -4, 0, 16, 15, 13, 0, 0, 401, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0x0181, -4, 0, 16, 15, 13, 0, 0, 440, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0x0181, -4, 0, 16, 15, 13, 0, 0, 387, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0x0181, -4, 0, 16, 12, 12, 0, 0, 595, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0x0181, -64, 0, 16, 15, 13, 0, 0, 574, 0, 0, 0, 0, 0, 1024, 512, 0 },
    { 0x0181, -64, 0, 16, 20, 20, 0, 0, 442, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0x0181, -64, 0, 16, 20, 20, 0, 0, 458, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0x0181, -64, 0, 16, 20, 20, 0, 0, 474, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0x0181, -64, 0, 16, 20, 20, 0, 0, 490, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0x0181, -64, 0, 16, 20, 20, 0, 0, 511, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0x0181, -64, 0, 16, 20, 20, 0, 0, 527, 0, 0, 0, 0, 0, 0, 512, 0 },
    { 0x0080, -4, 0, 16, 43, 31, 0, 0, 1305, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0x0080, -64, 0, 16, 15, 13, 0, 0, 812, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0x0080, -64, 0, 16, 15, 13, 0, 0, 816, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0x0080, -64, 0, 16, 15, 13, 0, 0, 820, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0x0080, -64, 0, 16, 15, 13, 0, 0, 823, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0x0181, -64, 0, 1, 36, 34, 0, 0, 548, 0, 0, 0, 0, 0, 0, 512, 0 },
    { 0x0181, -64, 0, 16, 16, 16, 0, 0, 574, 0, 0, 0, 0, 0, 1024, 512, 0 },
    { 0x0181, -64, 0, 16, 16, 16, 0, 0, 564, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0x0181, -4, 0, 16, 15, 13, 0, 0, 507, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0x0181, -4, 0, 16, 15, 13, 0, 0, 508, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0x0181, -4, 0, 16, 15, 13, 0, 0, 509, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0x0080, -64, 0, 16, 15, 13, 0, 0, 854, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0x0080, -64, 0, 16, 48, 48, 0, 0, 851, 0, 0, 0, 0, 0, 4096, 0, 0 },
    { 0x0181, -64, 0, 16, 2, 2, 0, 0, 848, 0, 0, 0, 0, 0, 100, 0, 0 },
    { 0x0181, -64, 0, 16, 20, 20, 0, 0, 509, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0x0181, -64, 0, 16, 20, 20, 0, 0, 507, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0x0181, -64, 0, 16, 20, 20, 0, 0, 508, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0x0181, -64, 0, 16, 20, 20, 0, 0, 590, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0x0181, -64, 0, 16, 20, 20, 0, 0, 589, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0x0181, -64, 0, 16, 20, 20, 0, 0, 603, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0x0181, -64, 0, 16, 20, 20, 0, 0, 586, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0x0181, -64, 0, 16, 20, 20, 0, 0, 578, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0x0181, 0, 0, 32, 18, 18, 0, 0, 883, 0, 0, 0, 0, 0, 11108, 0, 0 },
    { 0x0080, -64, 0, 32, 24, 24, 0, 0, 942, 0, 0, 0, 0, 0, 11364, 0, 0 },
    { 0x0080, -64, 0, 32, 18, 18, 0, 0, 945, 0, 0, 0, 0, 0, 11364, 0, 0 },
    { 0x0080, -64, 0, 32, 20, 20, 0, 0, 948, 0, 0, 0, 0, 0, 11364, 0, 0 },
    { 0x0080, -64, 0, 32, 18, 18, 0, 0, 951, 0, 0, 0, 0, 0, 11620, 0, 0 },
    { 0x0080, -64, 0, 32, 13, 13, 0, 0, 954, 0, 0, 0, 0, 0, 11620, 0, 0 },
    { 0x0080, -64, 0, 32, 20, 20, 0, 0, 947, 0, 0, 0, 0, 0, 100, 0, 0 },
    { 0x0080, -64, 0, 32, 26, 26, 0, 0, 1003, 0, 0, 0, 0, 0, 13156, 0, 0 },
    { 0x0080, -64, 0, 32, 26, 26, 0, 0, 1006, 0, 0, 0, 0, 0, 13156, 0, 0 },
    { 0x0080, -64, 0, 32, 26, 26, 0, 0, 1007, 0, 0, 0, 0, 0, 13156, 0, 0 },
    { 0x0080, -64, 0, 32, 26, 26, 0, 0, 1001, 0, 0, 0, 0, 0, 100, 0, 0 },
    { 0x0080, -64, 0, 32, 26, 26, 0, 0, 1002, 0, 0, 0, 0, 0, 100, 0, 0 },
    { 0x0080, -64, 0, 32, 26, 26, 0, 0, 998, 0, 0, 0, 0, 0, 100, 0, 0 },
    { 0x0080, -64, 0, 32, 26, 26, 0, 0, 999, 0, 0, 0, 0, 0, 100, 0, 0 },
    { 0x0181, -7, 0, 32, 30, 24, 0, 0, 647, 0, 0, 0, 0, 0, 100, 0, 0 },
    { 0x0181, -7, 0, 32, 30, 23, 0, 0, 655, 0, 0, 0, 0, 0, 100, 0, 0 },
    { 0x0181, -7, 0, 32, 30, 24, 0, 0, 663, 0, 0, 0, 0, 0, 100, 0, 0 },
    { 0x0181, -7, 0, 32, 27, 26, 0, 0, 646, 0, 0, 0, 0, 0, 100, 0, 0 },
    { 0x0181, -7, 0, 32, 31, 29, 0, 0, 613, 0, 0, 0, 0, 0, 100, 0, 0 },
    { 0x0080, -64, 0, 16, 22, 22, 0, 0, 355, 0, 0, 0, 0, 0, 13312, 0, 0 },
    { 0x0181, 0, 0, 32, 14, 14, 0, 0, 608, 1536, 0, 0, 0, 0, 100, 0, 0 },
    { 0x0181, 0, 0, 32, 17, 17, 0, 0, 638, 1536, 0, 0, 0, 0, 100, 0, 0 },
    { 0x0181, -64, 0, 32, 17, 17, 0, 0, 1209, 1536, 0, 0, 0, 0, 100, 0, 0 },
    { 0x0080, -64, 0, 16, 15, 13, 0, 0, 813, 0, 0, 0, 0, 0, 100, 0, 0 },
    { 0x0080, -64, 0, 16, 15, 13, 0, 0, 817, 0, 0, 0, 0, 0, 100, 0, 0 },
    { 0x0080, -64, 0, 16, 15, 13, 0, 0, 821, 0, 0, 0, 0, 0, 100, 0, 0 },
    { 0x0080, -64, 0, 16, 15, 13, 0, 0, 824, 0, 0, 0, 0, 0, 100, 0, 0 },
    { 0x0080, -64, 0, 16, 28, 28, 0, 0, 1221, 0, 0, 0, 0, 0, 14948, 0, 0 },
    { 0x0080, -64, 0, 16, 28, 28, 0, 0, 1225, 0, 0, 0, 0, 0, 14948, 0, 0 },
    { 0x0080, -64, 0, 16, 28, 28, 0, 0, 1229, 0, 0, 0, 0, 0, 14948, 0, 0 },
    { 0x0080, -64, 0, 16, 28, 28, 0, 0, 1239, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0x0080, -64, 0, 16, 18, 14, 0, 0, 364, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0x0080, -64, 0, 16, 22, 18, 0, 0, 365, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0x0080, -64, 0, 16, 22, 18, 0, 0, 366, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0x0080, -64, 0, 16, 22, 18, 0, 0, 367, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0x0080, -64, 0, 16, 22, 18, 0, 0, 368, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0x0080, -64, 0, 16, 24, 26, 0, 0, 2286, 0, 0, 0, 0, 0, 17664, 0, 0 },
};
