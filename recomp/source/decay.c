#include "gstate.h"
/* Probabilistic linked-record decay recovered from MAJIK.EXE. */

struct decaying_record {
    char unused_00[0x0c];
    int kind;
    char unused_0e[4];
    int amount;
};

struct display_cell {
    unsigned char symbol;
    unsigned char flags;
};

struct display_state_record {
    char unused_0000[0x13b];
    struct display_cell far (*cells)[50];
};

#define display_state_record \
    (*(struct display_state_record far *)QMAJIK_GAME_DATA_BASE)
extern int random_below();
#ifdef QMAJIK_COMBAT_TRANSLATION_UNIT
extern void far * find_record_by_key_8();
#else
extern void far * find_record_by_key_8();
#endif
extern int unlink_cell_link();
extern int recycle_node_chain();
extern int write_message_line();

static char missing_position_message[] = "rda";

int decay_position_record(struct decaying_record far *record)
{
    struct decaying_record far *position;
    int row;
    int column;

    if (record->kind == 0x80)
        return 1;
    if (random_below(20) >= 3) {
        record->amount = record->amount - record->amount / 3;
        if ((position = find_record_by_key_8(record, 0x47)) == 0) {
            write_message_line(missing_position_message);
            return 1;
        }
        row = position->amount >> 8;
        column = position->amount & 0xff;
        if (record->amount < 5) {
            unlink_cell_link(record, row, column);
            recycle_node_chain(record);
            display_state_record.cells[row][column].flags |= 1;
            return 1;
        }
    }
    return 0;
}
