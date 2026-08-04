#include "gstate.h"
/* Decaying record movement and removal recovered from MAJIK.EXE. */

struct drift_record {
    char unused_00[0x0c];
    int kind;
    char unused_0e[4];
    int amount;
};

struct drift_position {
    char unused_00[0x12];
    int packed_position;
};

struct drift_cell {
    char unused_00[6];
    int terrain_kind;
};

struct drift_row {
    struct drift_cell cells[50];
};

struct drift_display_cell {
    unsigned char glyph;
    unsigned char flags;
};

struct drift_display_row {
    struct drift_display_cell cells[50];
};

struct drift_shared_state {
    char unused_0000[0x108];
    struct drift_row far *cells;
    char unused_010c[0x2f];
    struct drift_display_row far *display;
};

static char drift_missing_position[] = "dcl";
static char drift_missing_new_position[] = "dcl2";

#define shared_drift_state \
    (*(struct drift_shared_state far *)QMAJIK_GAME_DATA_BASE)
extern unsigned char nd000a;
#define drift_column_delta ((int far *)(&nd000a - 20))
#define drift_row_delta ((int far *)(&nd000a))
extern int random_below();
extern void far * find_record_by_key_8();
extern int unlink_cell_link();
extern int recycle_node_chain();
extern int position_in_bounds();
extern int add_node_chain_to_cell();
extern int write_message_line();

int update_decaying_record(struct drift_record far *record)
{
    struct drift_position far *position;
    int new_row;
    int new_column;
    int direction;
    int terrain_kind;
    register int row;
    register int column;

    if (record->kind == 0x80)
        return 1;
    if (random_below(20) >= 2) {
        record->amount = record->amount - record->amount / 3 - 1;
        if ((position = find_record_by_key_8(record, 0x47)) == 0) {
            write_message_line(drift_missing_position);
            return 1;
        }

        row = position->packed_position >> 8;
        column = position->packed_position & 0xff;
        if (record->amount < 2) {
            unlink_cell_link(record, row, column);
            recycle_node_chain(record);
            shared_drift_state.display[row].cells[column].flags |= 1;
            return 1;
        }

        if (random_below(20) < 15) {
            do {
                direction = random_below(9);
            } while (direction == 5);
            new_row = drift_row_delta[direction] + row;
            new_column = drift_column_delta[direction] + column;
            if (position_in_bounds(new_row, new_column) != 0) {
                terrain_kind =
                    shared_drift_state.cells[new_row]
                        .cells[new_column]
                        .terrain_kind;
                if (terrain_kind != 3 && terrain_kind != 8) {
                    unlink_cell_link(record, row, column);
                    shared_drift_state.display[row]
                        .cells[column]
                        .flags |= 1;
                    add_node_chain_to_cell(new_row, new_column, record);
                    shared_drift_state.display[new_row]
                        .cells[new_column]
                        .flags |= 1;
                    if ((position =
                             find_record_by_key_8(record, 0x47)) == 0) {
                        write_message_line(drift_missing_new_position);
                        return 1;
                    }
                    position->packed_position =
                        new_row << 8 | new_column;
                }
            }
        }
    }
    return 0;
}
