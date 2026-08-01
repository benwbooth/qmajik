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

extern struct display_state_record display_state_record;
extern int random_below(int limit);
extern struct decaying_record far *find_record(void far *records, int kind);
extern void detach_position_record(struct decaying_record far *record,
                                   int row, int column);
extern void release_chain_record(struct decaying_record far *record);
extern void display_message(char far *message);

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
        if ((position = find_record(record, 0x47)) == 0) {
            display_message(missing_position_message);
            return 1;
        }
        row = position->amount >> 8;
        column = position->amount & 0xff;
        if (record->amount < 5) {
            detach_position_record(record, row, column);
            release_chain_record(record);
            display_state_record.cells[row][column].flags |= 1;
            return 1;
        }
    }
    return 0;
}
