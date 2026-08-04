#include "gstate.h"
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

extern unsigned char type_data_tail;
#define split_definitions \
    ((struct split_definition far *)(&type_data_tail - 4257U))
#define shared_split_state \
    (*(struct split_shared_state far *)QMAJIK_GAME_DATA_BASE)

int split_source_records(struct split_source far *source,
                         int row, int column)
{
    struct split_record far *record;
    register int count;
    register unsigned int source_kind;

    play_sound_effect(0x0e);
    source_kind = source->kind;
    count = source->amount /
            split_definitions[source_kind & 0x7fff].divisor;

    if (source_kind == 0x804f)
        record = create_word_record(0x803e, 0, source->amount, 0, 0);
    else if (source_kind == 0x8051)
        record = create_word_record(0x803d, 0, source->amount, 0, 0);
    else
        record = create_word_record(0x803f, 0, source->amount, 0, 0);

    apply_bounded_area(record, count, row, column);
    record->amount = source->amount / 2 + 1;
    record->kind = 0x802a;
    apply_bounded_area(record, count / 2 + 1, row, column);
    record->kind = 0x801f;
    apply_bounded_area(record, count / 2 + 1, row, column);

    if (source_kind == 0x804f) {
        record->kind = 0x8020;
        apply_bounded_area(record, count / 7 + 1, row, column);
    } else if (source_kind == 0x8051) {
        record->kind = 0x8014;
        apply_bounded_area(record, count / 2 + 1, row, column);
    }

    recycle_node_chain(record);
    refresh_actor_view_edges(shared_split_state.current_actor);
    return 1;
}


#undef shared_split_state
#undef split_definitions
