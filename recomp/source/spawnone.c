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

extern struct shared_map_state_record shared_map_state;
extern struct effect_variant effect_variants[];
extern void select_display_mode(int mode);
extern int random_below(int limit);
extern struct generated_record far *create_generated_record(
    unsigned int kind, int first, int level, int second, int third);
extern void place_generated_record(struct generated_record far *record,
                                   int scaled_value, int row, int column);
extern void release_generated_record(struct generated_record far *record);

int spawn_random_single_record(void)
{
    int scaled_value;
    int column;
    struct generated_record far *record;
    register unsigned int kind;
    register int row;

    select_display_mode(14);
    if (random_below(10) < 4)
        kind = 0x803e;
    else if (random_below(10) < 6)
        kind = 0x803d;
    else
        kind = 0x803f;

    scaled_value = (shared_map_state.room_value / 4 + 1) /
        effect_variants[kind & 0x7fff].divisor;
    record = create_generated_record(kind, 0,
                                     shared_map_state.room_value / 4 + 1,
                                     0, 0);

    do {
        row = random_below(24) + shared_map_state.view_row - 1;
        column = random_below(16) + shared_map_state.view_column - 1;
    } while (shared_map_state.map_cells[row][column].kind != 2);

    place_generated_record(record, scaled_value, row, column);
    release_generated_record(record);
    return 0;
}
