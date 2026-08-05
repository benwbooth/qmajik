#include "gstate.h"
/* Record-position selection recovered from MAJIK.EXE. */

/* Partial view of a creature record (recomp/NAMING.md). */
struct position_record {
    struct position_record far *next;
    struct position_record far *previous;
    unsigned int kind;          /* +0x08 */
    unsigned int handler;       /* +0x0a */
    void far *active_state;     /* +0x0c: header flags/tag words; non-zero for a
                                   creature steered like the player */
    struct position_record far *quarry; /* +0x10: what it has fixed on */
    void far *stats;            /* +0x14 */
    void far *pack;             /* +0x18 */
    void far *slots;            /* +0x1c */
    unsigned char allocator_cleared_bytes[4];       /* +0x20 allocator-cleared bytes; no gameplay reader recovered */
    int action_count;           /* +0x24 */
    unsigned char variant;      /* +0x26 */
    unsigned char kind_index;   /* +0x27 */
    unsigned char level;        /* +0x28 */
    unsigned char armour;       /* +0x29 */
    unsigned char shield;       /* +0x2a */
    unsigned char row;
    unsigned char column;
    unsigned char state_flags;  /* +0x2d: bit 0x4 is the third exclusive state bit */
};

/* The hero pointer at DGROUP+0x143 (0x4_06B3). */
#define active_record \
    (*(void far * near *)(QMAJIK_GAME_DATA_BASE + QMAJIK_HERO_POINTER_OFFSET))
extern int pick_map_target(struct position_record far *record,
                                    unsigned far *row,
                                    unsigned far *column);

/* Choose the square a record's action aims at: the hero -- or a steered
   creature in state 0x4 -- picks interactively; a creature with a quarry
   aims at the quarry's square; anything else aims at its own. Answers
   what pick_map_target answers, 1 for a quarry, 0 for the fallback. */
int resolve_record_position(struct position_record far *record,
                            unsigned far *row, unsigned far *column)
{
    if (active_record == record ||
        (record->active_state != 0 && (record->state_flags & 4) != 0))
        return pick_map_target(record, row, column);
    if (record->quarry != 0) {
        *row = record->quarry->row;
        *column = record->quarry->column;
        return 1;
    }
    *row = record->row;
    *column = record->column;
    return 0;
}

#undef active_record
