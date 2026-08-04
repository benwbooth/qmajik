#include "gstate.h"
/* General map-cell record amount update recovered from MAJIK.EXE. */

struct amount_record {
    char unused_00[0x12];
    unsigned int amount;
};

struct map_cell {
    char unused_00[4];
    int object_index;
    char unused_06[2];
};

typedef struct map_cell map_row[50];

struct display_cell {
    unsigned char symbol;
    unsigned char flags;
};

typedef struct display_cell display_row[50];

struct shared_map_state_record {
    char unused_0000[0x108];
    map_row far *map_cells;
    char unused_010c[0x2f];
    display_row far *display_cells;
};

extern unsigned char actor_detach_error;
#define shared_map_state \
    (*(struct shared_map_state_record far *)QMAJIK_GAME_DATA_BASE)
#define object_table \
    (*(void far * far * near *)(&actor_detach_error + 8U))
extern int position_in_bounds(int row, int column);
#ifndef QMAJIK_EFFECT_TRANSLATION_UNIT
extern void far *find_record_by_key_8();
#endif
extern void far *create_word_record();
extern void add_node_chain_to_cell(int row, int column,
                                   struct amount_record far *record);
extern void remove_cell_link(int row, int column,
                             struct amount_record far *record);

int update_cell_record_amount(int row, int column, int kind,
                              unsigned int scale, unsigned int amount)
{
    struct amount_record far *record;

    if (position_in_bounds(row, column) != 0) {
        record = find_record_by_key_8(
            object_table[
                shared_map_state.map_cells[row][column].object_index],
            kind);
        if (record == 0) {
            record = create_word_record(kind, 0, 0, 0, 0);
            add_node_chain_to_cell(row, column, record);
        }
        if (record != 0) {
            record->amount += scale * amount;
            if (record->amount == 0)
                remove_cell_link(row, column, record);
        }
        shared_map_state.display_cells[row][column].flags |= 1;
    }
    return 0;
}
