#ifndef QMAJIK_PUBLIC_API_H
#define QMAJIK_PUBLIC_API_H

#include "actors.h"

/*
 * Names for data and routines recovered from MAJIK.EXE.  Storage definitions
 * will move into the reconstructed data modules as their layouts are
 * recovered; game functions should refer to these symbols, not original load
 * segments.
 */

extern qmajik_actor far *hero;            /* the hero pointer (0x406B3) */
extern unsigned char far *terrain_table; /* drawn character grid (0x406AB) */
extern int view_top;                     /* first map row shown (0x40684) */
extern int view_left;                    /* first map column shown (0x40686) */
extern int step_across;                  /* a square's pixel step across */
extern int step_down;                    /* a square's pixel step down */
extern void far *wipe_image;             /* image drawn to blank a square */
extern char parked_glyph;                /* one-character glyph string (0x405D0) */

#endif
