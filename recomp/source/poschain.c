/* Positioned record-chain application recovered from MAJIK.EXE. */

struct compact_position {
    char unused_00[0x0d];
    unsigned char row;
    unsigned char column;
};

struct effect_record {
    struct effect_record far *next;
    char unused_04[4];
    unsigned int kind;
    char unused_0a[2];
    unsigned int flags;
    char unused_0e[4];
    int amount;
};

struct type_definition {
    char unused_00[3];
    unsigned char divisor;
    char unused_04[29];
};

extern struct type_definition type_table[];
extern void apply_positioned_amount(struct effect_record far *record,
                                    int amount, int row, int column);

static int positioned_row;
static int positioned_column;

int apply_positioned_chain(struct compact_position far *position,
                           struct effect_record far *record)
{
    int scaled_amount;
    register int row;
    register int column;

    row = position->row;
    column = position->column;
    positioned_row = row;
    positioned_column = column;

    while (record != 0) {
        scaled_amount = record->amount /
            ((struct type_definition near *)type_table)
                [record->kind & 0x7fff].divisor;
        apply_positioned_amount(record, scaled_amount, row, column);
        if ((record->flags & 2) == 0)
            break;
        record = record->next;
    }
    return 0;
}
