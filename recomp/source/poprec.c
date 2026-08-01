/* Random linked-record population pass recovered from MAJIK.EXE. */

struct map_cell {
    char unused_00[6];
    int kind;
};

struct generated_record {
    char unused_00[0x0c];
    unsigned int flags;
};

typedef struct map_cell map_row[50];

struct shared_map_state_record {
    char unused_0000[0x108];
    map_row far *map_cells;
    char unused_010c[0x14];
    int room_value;
};

extern struct shared_map_state_record shared_map_state;
extern int random_below(int limit);
extern struct generated_record far *create_generated_record(
    int kind, int first, int second, int third, int fourth);
extern void link_generated_records(struct generated_record far *first,
                                   struct generated_record far *second);
extern void place_generated_record(int row, int column,
                                   struct generated_record far *record);
extern void add_high_level_feature(int row, int column);

int populate_random_linked_records(void)
{
    struct generated_record far *first;
    struct generated_record far *second;
    struct generated_record far *third;
    int index;
    register int row;
    register int column;

    for (index = 0; index < 25; ++index) {
        do {
            row = random_below(98) + 1;
            column = random_below(48) + 1;
        } while (shared_map_state.map_cells[row][column].kind != 2);

        first = create_generated_record(0x429, 0, random_below(10),
                                        0x45e, 0x11);
        first->flags |= 1;
        second = create_generated_record(0x47, 0,
                                         (row << 8) | column, 0, 0);
        link_generated_records(first, second);
        second->flags |= 1;
        third = create_generated_record(0x48, 0, 0xa7, 0x413, 0);
        link_generated_records(second, third);
        place_generated_record(row, column, first);

        if (shared_map_state.room_value > 20 && random_below(20) < 10)
            add_high_level_feature(row, column);
    }
    return 0;
}
