#include "qapi.h"
#include "gstate.h"
/* Whole-map razing pass (release every square's records) recovered from MAJIK.EXE. */

/* floor_list_table is the linker's anchor for the list-table region
   at 0x40ACA: +0 the floor lists, +4 the creature lists (0x40ACE), +8
   the record/room lists (0x40AD2). */
extern unsigned char floor_list_table;
#define first_object_table \
    (*(void far * far * far *)&floor_list_table)
#define second_object_table \
    (*(void far * far * far *)(&floor_list_table + 8U))
#define third_object_table \
    (*(void far * far * far *)(&floor_list_table + 4U))
#ifndef __clang__
extern int set_square_kind();
#endif
#ifndef __clang__
extern int remove_cell_object();
#endif
#ifndef __clang__
extern int remove_map_cell_link();
#endif
#ifndef __clang__
extern int remove_creature_at();
#endif
#ifndef __clang__
extern void rebuild_related_references(void);
#endif

/* Raze the map (MAJIK+0x095AB; the shims' raze_the_map, the mapall TU's
   initialize_map_grid): write the walled kind (3) over every square and
   release whatever hangs off it - the floor chain, the room-slot record
   chain, and the creature entry, each through its own list table - then
   let rebuild_related_references settle what pointed at them. */
int raze_the_map(void)
{
    register int row;
    register int column;

    for (row = 0; row < QMAJIK_MAP_ROWS; ++row) {
        for (column = 0; column < QMAJIK_MAP_COLUMNS; ++column) {
            set_square_kind(row, column, QMAJIK_TERRAIN_WALLED, 0);
            if (first_object_table[
                    shared_game_state.grid[row][column].floor_list] != 0)
                remove_cell_object(row, column);
            if (second_object_table[
                    shared_game_state.grid[row][column].record_list] != 0)
                remove_map_cell_link(row, column);
            if (third_object_table[
                    shared_game_state.grid[row][column].creature] != 0)
                remove_creature_at(row, column);
        }
    }
    rebuild_related_references();
    return 0;
}
