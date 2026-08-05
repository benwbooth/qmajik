#include "qconst.h"
/* Visible-quarry map blink wrapper recovered from MAJIK.EXE. */

/* Creature-record view of the quarry: its square, state and glyph. */
struct target_blink_actor {
    char creature_head[0x24];       /* +0x00: links, effect/stats/item pointers */
    int stored_moves;               /* +0x24: banked turn credit */
    unsigned char variant;          /* +0x26: variant template index */
    unsigned char kind_index;       /* +0x27: creature-kind index */
    unsigned char level;            /* +0x28 */
    unsigned char armour;           /* +0x29 */
    unsigned char shield;           /* +0x2a */
    unsigned char row;              /* +0x2b: the square it stands on */
    unsigned char column;           /* +0x2c */
    unsigned char state_flags;      /* +0x2d: 0x80 = no longer there */
    unsigned char glyph;            /* +0x2e: display code */
};

/* Creature-record view of the watcher: only its quarry link is read. */
struct target_blink_context {
    struct target_blink_context far *next;     /* +0x00: pool-record chain */
    struct target_blink_context far *previous; /* +0x04 */
    void far *effects;                         /* +0x08: the creature's effect chain */
    void far *owner;                           /* +0x0c */
    struct target_blink_actor far *quarry;     /* +0x10: what it has fixed on */
};

extern int blink_map_position(unsigned char glyph, int row, int column);

/* Blink the square of the creature's quarry on the map, unless the
   quarry is gone (state 0x80) or nothing has been fixed on. */
int blink_visible_target(struct target_blink_context far *context)
{
    if (context->quarry != 0 && (context->quarry->state_flags & QMAJIK_CREATURE_GONE) == 0)
        blink_map_position(context->quarry->glyph,
                           context->quarry->row,
                           context->quarry->column);
    return 0;
}
