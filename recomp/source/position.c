#include "qapi.h"
#include "gstate.h"
/* Record-position selection recovered from MAJIK.EXE. */

/* The hero pointer at DGROUP+0x143 (0x4_06B3). */
#define active_record \
    (*(void far * near *)(QMAJIK_GAME_DATA_BASE + QMAJIK_HERO_POINTER_OFFSET))
#ifndef __clang__
extern int pick_map_target(qmajik_actor far *record,
                                    unsigned far *row,
                                    unsigned far *column);
#endif

/* Choose the square a record's action aims at: the hero -- or a steered
   creature in state 0x4 -- picks interactively; a creature with a quarry
   aims at the quarry's square; anything else aims at its own. Answers
   what pick_map_target answers, 1 for a quarry, 0 for the fallback. */
int resolve_record_position(qmajik_actor far *record,
                            unsigned far *row, unsigned far *column)
{
    if (active_record == record ||
        (record->leader != 0 &&
         (record->state_flags & QMAJIK_CREATURE_CASTING) != 0))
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
