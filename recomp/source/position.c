#include "gstate.h"
/* Record-position selection recovered from MAJIK.EXE. */

struct position_record {
    char unused[0x0c];
    void far *guard;
    struct position_record far *source;
    char unused_20[0x17];
    unsigned char row;
    unsigned char column;
    unsigned char flags;
};

#define active_record \
    (*(void far * near *)(QMAJIK_GAME_DATA_BASE + 323U))
extern int pick_map_target(struct position_record far *record,
                                    unsigned far *row,
                                    unsigned far *column);

int resolve_record_position(struct position_record far *record,
                            unsigned far *row, unsigned far *column)
{
    if (active_record == record ||
        (record->guard != 0 && (record->flags & 4) != 0))
        return pick_map_target(record, row, column);
    if (record->source != 0) {
        *row = record->source->row;
        *column = record->source->column;
        return 1;
    }
    *row = record->row;
    *column = record->column;
    return 0;
}

#undef active_record
