#ifndef QMAJIK_GAMESTATE_H
#define QMAJIK_GAMESTATE_H

/* Shared DGROUP-base recovery for the source recovered from MAJIK.EXE. */

/*
 * The original DGROUP begins ten bytes before its first C data object.
 * Anchor ordinary C references to that real object, then recover the group
 * base with pointer arithmetic so Turbo C emits the original field offsets.
 */
extern unsigned char gameinit_data_prefix;
#define QMAJIK_GAME_DATA_BASE \
    ((unsigned char near *)&gameinit_data_prefix - 10U)

#endif
