#include "qapi.h"
#include "gstate.h"
/* Close circular blast (three to six squares) recovered from MAJIK.EXE. */

/* Partial view of the game-state block at DGROUP 0x40570 (see
   recomp/NAMING.md): only the grid pointer and the dungeon level are
   read here. */

#ifndef __clang__
extern int rand(void);
#endif
#ifndef __clang__
extern int ellipse_random_below(int limit);
#endif
#ifndef __clang__
extern int position_in_bounds(int row, int column);
#endif
#ifndef __clang__
extern int reset_square();
#endif
#ifndef __clang__
extern int set_square_kind();
#endif

/* Blast a small circle around a point (MAJIK+0x087E9; the shims'
   blast_close_circle, the mapall TU's carve_small_circular_room).
   Reach is d4+3; one quadrant is walked and mirrored into four,
   resetting every square inside to plain and noting already-marked
   squares (kind 2). The spread only stretches the column loop's bound -
   the squared-distance test still cuts at the radius, so the shape
   stays a circle - and, like the density roll, is otherwise only read
   by the scatter block at the end, which is dead in the original: its
   guard is read after the loop indices have passed their bounds. Both
   rolls still move the shared generator on, which is why they are
   kept. */
int blast_close_circle(int center_row, int center_column)
{
    int radius;
    int would_scatter;
    int spread;
    int hit_something;
    register int row_delta;
    register int column_delta;

    radius = rand() % 4 + 3;
    hit_something = 0;
    if (rand() % 30 < shared_game_state.dungeon_level)
        would_scatter = 1;
    else
        would_scatter = 0;
    spread = ellipse_random_below(3) + 2;

    for (row_delta = 0; row_delta <= radius; ++row_delta) {
        for (column_delta = 0;
             column_delta <= spread * radius; ++column_delta) {
            if (row_delta * row_delta + column_delta * column_delta <=
                radius * radius) {
                if (position_in_bounds(center_row + row_delta,
                                           center_column + column_delta)) {
                    if (shared_game_state.grid[center_row + row_delta]
                                            [center_column + column_delta]
                                                .terrain == QMAJIK_TERRAIN_OCCUPIED)
                        hit_something = 1;
                    reset_square(center_row + row_delta,
                                           center_column + column_delta, 0);
                }
                if (position_in_bounds(center_row - row_delta,
                                           center_column + column_delta)) {
                    if (shared_game_state.grid[center_row - row_delta]
                                            [center_column + column_delta]
                                                .terrain == QMAJIK_TERRAIN_OCCUPIED)
                        hit_something = 1;
                    reset_square(center_row - row_delta,
                                           center_column + column_delta, 0);
                }
                if (position_in_bounds(center_row + row_delta,
                                           center_column - column_delta)) {
                    if (shared_game_state.grid[center_row + row_delta]
                                            [center_column - column_delta]
                                                .terrain == QMAJIK_TERRAIN_OCCUPIED)
                        hit_something = 1;
                    reset_square(center_row + row_delta,
                                           center_column - column_delta, 0);
                }
                if (position_in_bounds(center_row - row_delta,
                                           center_column - column_delta)) {
                    if (shared_game_state.grid[center_row - row_delta]
                                            [center_column - column_delta]
                                                .terrain == QMAJIK_TERRAIN_OCCUPIED)
                        hit_something = 1;
                    reset_square(center_row - row_delta,
                                           center_column - column_delta, 0);
                }
            }
        }
    }

    /* Dead in the original: both loop indices have passed their bounds
       by the time this guard is read. */
    if (would_scatter == 1 && row_delta < radius &&
        column_delta < spread * radius) {
        if (position_in_bounds(center_row + row_delta,
                                   center_column + column_delta) &&
            rand() % 10 < 1)
            set_square_kind(center_row + row_delta,
                                  center_column + column_delta, 8, 0);
        if (position_in_bounds(center_row - row_delta,
                                   center_column + column_delta) &&
            rand() % 10 < 1)
            set_square_kind(center_row - row_delta,
                                  center_column + column_delta, 8, 0);
        if (position_in_bounds(center_row + row_delta,
                                   center_column - column_delta) &&
            rand() % 10 < 1)
            set_square_kind(center_row + row_delta,
                                  center_column - column_delta, 8, 0);
        if (position_in_bounds(center_row - row_delta,
                                   center_column - column_delta) &&
            rand() % 10 < 1)
            set_square_kind(center_row - row_delta,
                                  center_column - column_delta, 8, 0);
    }
    return hit_something;
}
