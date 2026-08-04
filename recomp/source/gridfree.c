#include "gstate.h"
/* Whole-map object-table cleanup pass recovered from MAJIK.EXE. */

struct map_cell {
    int first_index;
    int second_index;
    int third_index;
    char unused_06[2];
};

typedef struct map_cell map_row[50];

struct shared_map_state_record {
    char unused_0000[0x108];
    map_row far *map_cells;
};

extern unsigned char actor_detach_error;
#define shared_map_state \
    (*(struct shared_map_state_record far *)QMAJIK_GAME_DATA_BASE)
#define first_object_table \
    (*(void far * far * far *)&actor_detach_error)
#define second_object_table \
    (*(void far * far * far *)(&actor_detach_error + 8U))
#define third_object_table \
    (*(void far * far * far *)(&actor_detach_error + 4U))
extern int set_cell_kind();
extern int remove_cell_object();
extern int remove_map_cell_link();
extern int update_cell_object_at();
extern void rebuild_related_references(void);

int release_all_map_objects(void)
{
    register int row;
    register int column;

    for (row = 0; row < 100; ++row) {
        for (column = 0; column < 50; ++column) {
            set_cell_kind(row, column, 3, 0);
            if (first_object_table[
                    shared_map_state.map_cells[row][column].first_index] != 0)
                remove_cell_object(row, column);
            if (second_object_table[
                    shared_map_state.map_cells[row][column].third_index] != 0)
                remove_map_cell_link(row, column);
            if (third_object_table[
                    shared_map_state.map_cells[row][column].second_index] != 0)
                update_cell_object_at(row, column);
        }
    }
    rebuild_related_references();
    return 0;
}
