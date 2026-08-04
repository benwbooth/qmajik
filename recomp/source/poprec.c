#include "gstate.h"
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

#define shared_map_state \
    (*(struct shared_map_state_record far *)QMAJIK_GAME_DATA_BASE)
extern int random_below(int limit);
extern void far *create_word_record();
extern void insert_node_after(struct generated_record far *first,
                                   struct generated_record far *second);
extern int add_node_chain_to_cell();
extern void create_chained_cell_entity(int row, int column);

int populate_random_linked_records()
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

        first = create_word_record(0x429, 0, random_below(10),
                                        0x45e, 0x11);
        first->flags |= 1;
        second = create_word_record(0x47, 0,
                                         (row << 8) | column, 0, 0);
        insert_node_after(first, second);
        second->flags |= 1;
        third = create_word_record(0x48, 0, 0xa7, 0x413, 0);
        insert_node_after(second, third);
        add_node_chain_to_cell(row, column, first);

        if (shared_map_state.room_value > 20 && random_below(20) < 10)
            create_chained_cell_entity(row, column);
    }
    return 0;
}
