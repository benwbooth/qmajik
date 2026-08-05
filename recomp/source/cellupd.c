#include "qapi.h"
#include "gstate.h"
/* General map-cell record amount update recovered from MAJIK.EXE. */

/* The amount operation wraps as an unsigned word; the record itself is the
   canonical effect layout. */
typedef qmajik_effect_record unsigned_amount_record;

extern unsigned char floor_list_table;
#define object_table \
    (*(void far * far * near *)(&floor_list_table + 8U))
#ifndef __clang__
extern int position_in_bounds(int row, int column);
#endif
#ifndef QMAJIK_EFFECT_TRANSLATION_UNIT
#ifndef __clang__
extern void far *find_record_by_kind();
#endif
#endif
#ifndef __clang__
extern void far *make_record();
#endif
#ifndef __clang__
extern void add_node_chain_to_cell(int row, int column,
                                   unsigned_amount_record far *record);
#endif
#ifndef __clang__
extern void remove_cell_link(int row, int column,
                             unsigned_amount_record far *record);
#endif

/* Adjust the kind record hanging on a square's record list: find it
   (creating and attaching a fresh one when missing), add amount times
   polarity (plus or minus one, passed as unsigned) to its magnitude,
   detach it when the total reaches zero, and mark the square changed. */
int update_cell_record_amount(int row, int column, int kind,
                              unsigned int amount, unsigned int polarity)
{
    unsigned_amount_record far *record;

    if (position_in_bounds(row, column) != 0) {
        record = find_record_by_kind(
            object_table[
                shared_game_state.grid[row][column].record_list],
            kind);
        if (record == 0) {
            record = make_record(kind, 0, 0, 0, 0);
            add_node_chain_to_cell(row, column, record);
        }
        if (record != 0) {
            QMAJIK_EFFECT_UNSIGNED_MAGNITUDE(record) += amount * polarity;
            if (QMAJIK_EFFECT_UNSIGNED_MAGNITUDE(record) == 0)
                remove_cell_link(row, column, record);
        }
        shared_game_state.screen_cells[row][column].flags |=
            QMAJIK_TERRAIN_CHANGED;
    }
    return 0;
}
