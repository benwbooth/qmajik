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

extern struct drift_shared_state shared_drift_state;
extern int far drift_column_delta[];
extern int far drift_row_delta[];
extern int drift_random_below(int bound);
extern struct drift_position far *find_drift_position(
    struct drift_record far *record, int kind);
extern void remove_drift_record(struct drift_record far *record,
                                int row, int column);
extern void release_drift_record(struct drift_record far *record);
extern int drift_position_is_open(int row, int column);
extern void place_drift_record(int row, int column,
                               struct drift_record far *record);
extern void show_drift_error(char far *message);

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
    if (drift_random_below(20) >= 2) {
        record->amount = record->amount - record->amount / 3 - 1;
        if ((position = find_drift_position(record, 0x47)) == 0) {
            show_drift_error(drift_missing_position);
            return 1;
        }

        row = position->packed_position >> 8;
        column = position->packed_position & 0xff;
        if (record->amount < 2) {
            remove_drift_record(record, row, column);
            release_drift_record(record);
            shared_drift_state.display[row].cells[column].flags |= 1;
            return 1;
        }

        if (drift_random_below(20) < 15) {
            do {
                direction = drift_random_below(9);
            } while (direction == 5);
            new_row = drift_row_delta[direction] + row;
            new_column = drift_column_delta[direction] + column;
            if (drift_position_is_open(new_row, new_column) != 0) {
                terrain_kind =
                    shared_drift_state.cells[new_row]
                        .cells[new_column]
                        .terrain_kind;
                if (terrain_kind != 3 && terrain_kind != 8) {
                    remove_drift_record(record, row, column);
                    shared_drift_state.display[row]
                        .cells[column]
                        .flags |= 1;
                    place_drift_record(new_row, new_column, record);
                    shared_drift_state.display[new_row]
                        .cells[new_column]
                        .flags |= 1;
                    if ((position =
                             find_drift_position(record, 0x47)) == 0) {
                        show_drift_error(drift_missing_new_position);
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
