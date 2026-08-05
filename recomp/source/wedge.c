#include "qapi.h"
#include "gstate.h"
/* Bending corridor digger (segment sweeps that shrink as they go) recovered from MAJIK.EXE. */

/* Partial view of the game-state block at DGROUP 0x40570 (see
   recomp/NAMING.md): the digger uses the step tables, the grid pointer
   and the dungeon level. */

/* The corridor sub-direction table (0x409F0, the head of the mapall
   module's data): the direction each segment sweeps for a given digging
   direction. */
#ifdef QMAJIK_NATIVE_DATA_MAP
#define corridor_sweep_directions (*(int near (*)[10])((unsigned char near *)&map_data_base))
#else
int corridor_sweep_directions[10] = {0, 2, 3, 6, 1, 5, 9, 4, 7, 8};
#endif

#ifndef __clang__
extern int random_below(int limit);
#endif
#ifndef __clang__
extern int position_in_bounds(int row, int column);
#endif
#ifndef __clang__
extern int reset_square();
#endif

/* Dig a corridor (MAJIK+0x08BCA; the shims' dig_corridor, the mapall
   TU's carve_directional_wedge). Direction and size are optional: a
   direction of nought is rolled from eighteen faces halved, and a size
   of nought rolls the segment reach and the segment count separately
   (d10+10 each); a given size fixes them at twice the size and the
   size. Segment origins step in the asked direction while each segment
   sweeps in the sub-direction the table gives, two squares shorter per
   segment - which is what makes the dig bend. Squares already marked
   (kind 2) set the answer and are left alone; everything else along the
   way is reset to plain. */
int dig_corridor(int row, int column, int direction, int size)
{
    int segment;
    int segment_reach;
    int segment_count;
    int sweep_direction;
    int origin_row;
    int origin_column;
    int remaining;
    int hit_something;
    register int scan_row;
    register int scan_column;

    hit_something = 0;
    if (direction == 0)
        direction = random_below(18) / 2;
    origin_row = row;
    origin_column = column;
    if (size != 0) {
        segment_reach = size * 2;
        segment_count = size;
    } else {
        segment_reach = random_below(10) + 10;
        segment_count = random_below(10) + 10;
    }
    sweep_direction = corridor_sweep_directions[direction];

    if (position_in_bounds(row, column) != 0) {
        if (shared_game_state.grid[row][column].terrain == QMAJIK_TERRAIN_OCCUPIED)
            hit_something = 1;
        if (shared_game_state.grid[row][column].terrain != QMAJIK_TERRAIN_OCCUPIED)
            reset_square(row, column, shared_game_state.dungeon_level);
    }

    segment = 0;
    while (segment < segment_count) {
        remaining = segment_reach - segment * 2;
        scan_row = shared_game_state.row_steps[sweep_direction] + origin_row;
        scan_column =
            shared_game_state.column_steps[sweep_direction] + origin_column;
        while ((remaining -= 2) > 0) {
            if (position_in_bounds(scan_row, scan_column) != 0) {
                if (shared_game_state.grid[scan_row][scan_column].terrain == QMAJIK_TERRAIN_OCCUPIED)
                    hit_something = 1;
                if (shared_game_state.grid[scan_row][scan_column].terrain != QMAJIK_TERRAIN_OCCUPIED)
                    reset_square(scan_row, scan_column,
                                     shared_game_state.dungeon_level);
            }
            scan_row = shared_game_state.row_steps[sweep_direction] + scan_row;
            scan_column =
                shared_game_state.column_steps[sweep_direction] + scan_column;
        }
        origin_row = shared_game_state.row_steps[direction] + origin_row;
        origin_column = shared_game_state.column_steps[direction] + origin_column;
        if (position_in_bounds(origin_row, origin_column) == 0)
            break;
        segment++;
    }
    return hit_something;
}
