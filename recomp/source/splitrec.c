/* Definition-scaled record splitting recovered from MAJIK.EXE. */

struct split_source {
    char unused_00[8];
    unsigned int kind;
    char unused_0a[8];
    int amount;
};

struct split_definition {
    char unused_00[3];
    unsigned char divisor;
    char unused_04[0x1d];
};

struct split_record {
    char unused_00[8];
    int kind;
    char unused_0a[8];
    int amount;
};

struct split_shared_state {
    char unused_0000[0x143];
    void far *current_actor;
};

extern struct split_definition far split_definitions[];
extern struct split_shared_state shared_split_state;
extern void prepare_split_records(int mode);
extern struct split_record far *create_split_record(
    int kind, int zero, int amount, int linked_kind, int final_zero);
extern void place_split_record(struct split_record far *record, int count,
                               int row, int column);
extern void release_split_record(struct split_record far *record);
extern void refresh_split_actor(void far *actor);

int split_source_records(struct split_source far *source,
                         int row, int column)
{
    struct split_record far *record;
    register int count;
    register unsigned int source_kind;

    prepare_split_records(0x0e);
    source_kind = source->kind;
    count = source->amount /
            split_definitions[source_kind & 0x7fff].divisor;

    if (source_kind == 0x804f)
        record = create_split_record(0x803e, 0, source->amount, 0, 0);
    else if (source_kind == 0x8051)
        record = create_split_record(0x803d, 0, source->amount, 0, 0);
    else
        record = create_split_record(0x803f, 0, source->amount, 0, 0);

    place_split_record(record, count, row, column);
    record->amount = source->amount / 2 + 1;
    record->kind = 0x802a;
    place_split_record(record, count / 2 + 1, row, column);
    record->kind = 0x801f;
    place_split_record(record, count / 2 + 1, row, column);

    if (source_kind == 0x804f) {
        record->kind = 0x8020;
        place_split_record(record, count / 7 + 1, row, column);
    } else if (source_kind == 0x8051) {
        record->kind = 0x8014;
        place_split_record(record, count / 2 + 1, row, column);
    }

    release_split_record(record);
    refresh_split_actor(shared_split_state.current_actor);
    return 1;
}
