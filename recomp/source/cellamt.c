#include "qapi.h"
#include "gstate.h"
/* Cell light-amount record updates recovered from MAJIK.EXE. */

extern unsigned char floor_list_table;
/* The record-list table at 0x40ad2 (the anchor public sits at 0x40aca). */
#define cell_record_lists \
    (*(void far * far * far *)(&floor_list_table + 8U))
#ifndef __clang__
extern void far *find_record_by_kind();
#endif
#ifndef __clang__
extern void far *make_record();
#endif
#ifndef __clang__
extern void add_node_chain_to_cell();
#endif

/* Raise the square's light record (kind 0x25) by the source's amount,
   creating the record when the square has none, and mark the square
   changed so it is redrawn. */
int add_cell_light(qmajik_pool_record far *source, int row, int column)
{
    qmajik_pool_record far *record;

    shared_game_state.screen_cells[row][column].flags |=
        QMAJIK_TERRAIN_CHANGED;
    if ((record = find_record_by_kind(
             cell_record_lists[
                 shared_game_state.grid[row][column].record_list],
             QMAJIK_EFFECT_CELL_LIGHT)) != 0) {
        record->magnitude += source->magnitude;
    } else {
        record = make_record(
            QMAJIK_EFFECT_CELL_LIGHT, 0, source->magnitude, 0, 0);
        add_node_chain_to_cell(row, column, record);
    }
    return 1;
}

/* Lower the square's light record (kind 0x25) by the source's amount;
   a missing record is created holding the negated amount. */
int subtract_cell_light(qmajik_pool_record far *source,
                         int row, int column)
{
    qmajik_pool_record far *record;

    shared_game_state.screen_cells[row][column].flags |=
        QMAJIK_TERRAIN_CHANGED;
    if ((record = find_record_by_kind(
             cell_record_lists[
                 shared_game_state.grid[row][column].record_list],
             QMAJIK_EFFECT_CELL_LIGHT)) != 0) {
        record->magnitude += source->magnitude * -1;
    } else {
        record = make_record(
            QMAJIK_EFFECT_CELL_LIGHT, 0, source->magnitude * -1, 0, 0);
        add_node_chain_to_cell(row, column, record);
    }
    return 1;
}
