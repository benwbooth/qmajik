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

extern void far * far active_record;
extern int resolve_special_position(struct position_record far *record,
                                    unsigned far *row,
                                    unsigned far *column);

int resolve_record_position(struct position_record far *record,
                            unsigned far *row, unsigned far *column)
{
    if (active_record == record ||
        (record->guard != 0 && (record->flags & 4) != 0))
        return resolve_special_position(record, row, column);
    if (record->source != 0) {
        *row = record->source->row;
        *column = record->source->column;
        return 1;
    }
    *row = record->row;
    *column = record->column;
    return 0;
}
