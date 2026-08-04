#include "gstate.h"
/* Random single-record map spawning recovered from MAJIK.EXE. */

struct generated_record {
    char unused;
};

struct effect_variant {
    char unused_00[3];
    unsigned char divisor;
    char unused_04[29];
};

struct map_cell {
    char unused_00[6];
    int kind;
};

typedef struct map_cell map_row[50];

struct shared_map_state_record {
    char unused_0000[0x108];
    map_row far *map_cells;
    char unused_010c[8];
    int view_row;
    int view_column;
    char unused_0118[8];
    int room_value;
};

extern unsigned char type_data_tail;
#define shared_map_state \
    (*(struct shared_map_state_record far *)QMAJIK_GAME_DATA_BASE)
#define effect_variants ((struct effect_variant far *)(&type_data_tail - 4257U))
extern int random_below(int limit);

int spawn_random_single_record(void)
{
    int scaled_value;
    int column;
    struct generated_record far *record;
    register unsigned int kind;
    register int row;

    play_sound_effect(14);
    if (random_below(10) < 4)
        kind = 0x803e;
    else if (random_below(10) < 6)
        kind = 0x803d;
    else
        kind = 0x803f;

    scaled_value = (shared_map_state.room_value / 4 + 1) /
        effect_variants[kind & 0x7fff].divisor;
    record = create_word_record(kind, 0,
                                shared_map_state.room_value / 4 + 1,
                                0, 0);

    do {
        row = random_below(24) + shared_map_state.view_row - 1;
        column = random_below(16) + shared_map_state.view_column - 1;
    } while (shared_map_state.map_cells[row][column].kind != 2);

    apply_bounded_area(record, scaled_value, row, column);
    recycle_node_chain(record);
    return 0;
}


#undef effect_variants
#undef shared_map_state
