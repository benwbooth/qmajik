#include "qapi.h"
#include "gstate.h"
/* Wide circular blast (usually four to nine squares) recovered from MAJIK.EXE. */

/* Partial view of the game-state block at DGROUP 0x40570 (see
   recomp/NAMING.md): only the grid pointer and the dungeon level are
   read here. */

#ifndef __clang__
extern int rand(void);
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

/* Blast a circle around a point (MAJIK+0x08063; the shims'
   blast_wide_circle, the mapall TU's carve_circular_room). The reach is
   four to nine squares, or ten to nineteen one time in twenty. One
   quadrant is walked and mirrored into four - the same squared distance
   decides all four sides - resetting every square inside to plain;
   already-marked squares (kind 2) set the answer without stopping the
   pass. The scatter block at the end is dead in the original: the loop
   indices have already passed the radius when its guard is read, so it
   can never run - but the density roll before the loops still moves the
   shared generator on, which is why it is kept. */
int blast_wide_circle(int center_row, int center_column)
{
    int radius;
    int would_scatter;
    int hit_something;
    register int row_delta;
    register int column_delta;

    if (rand() % QMAJIK_CIRCLE_COMMON_ROLL_FACES <
            QMAJIK_CIRCLE_COMMON_ROLL_UNDER)
        radius = rand() % QMAJIK_CIRCLE_COMMON_RADIUS_FACES +
            QMAJIK_CIRCLE_COMMON_RADIUS_BASE;
    else
        radius = rand() % QMAJIK_CIRCLE_RARE_RADIUS_FACES +
            QMAJIK_CIRCLE_RARE_RADIUS_BASE;
    hit_something = 0;
    if (rand() % QMAJIK_CIRCLE_DENSITY_ROLL_FACES <
            shared_game_state.dungeon_level)
        would_scatter = 1;
    else
        would_scatter = 0;

    for (row_delta = 0; row_delta <= radius; ++row_delta) {
        for (column_delta = 0; column_delta <= radius; ++column_delta) {
            if (row_delta * row_delta + column_delta * column_delta <=
                radius * radius) {
                if (position_in_bounds(center_row + row_delta,
                                          center_column + column_delta)) {
                    if (shared_game_state.grid[center_row + row_delta]
                                          [center_column + column_delta].terrain ==
                        QMAJIK_TERRAIN_OCCUPIED)
                        hit_something = 1;
                    reset_square(center_row + row_delta,
                                          center_column + column_delta, 0);
                }
                if (position_in_bounds(center_row - row_delta,
                                          center_column + column_delta)) {
                    if (shared_game_state.grid[center_row - row_delta]
                                          [center_column + column_delta].terrain ==
                        QMAJIK_TERRAIN_OCCUPIED)
                        hit_something = 1;
                    reset_square(center_row - row_delta,
                                          center_column + column_delta, 0);
                }
                if (position_in_bounds(center_row + row_delta,
                                          center_column - column_delta)) {
                    if (shared_game_state.grid[center_row + row_delta]
                                          [center_column - column_delta].terrain ==
                        QMAJIK_TERRAIN_OCCUPIED)
                        hit_something = 1;
                    reset_square(center_row + row_delta,
                                          center_column - column_delta, 0);
                }
                if (position_in_bounds(center_row - row_delta,
                                          center_column - column_delta)) {
                    if (shared_game_state.grid[center_row - row_delta]
                                          [center_column - column_delta].terrain ==
                        QMAJIK_TERRAIN_OCCUPIED)
                        hit_something = 1;
                    reset_square(center_row - row_delta,
                                          center_column - column_delta, 0);
                }
            }
        }
    }

    /* Dead in the original: row_delta and column_delta have passed the
       radius by the time this guard is read. */
    if (would_scatter == 1 && row_delta < radius &&
        column_delta < radius) {
        if (position_in_bounds(center_row + row_delta,
                                  center_column + column_delta) &&
            rand() % QMAJIK_CIRCLE_DEAD_SCATTER_FACES <
                QMAJIK_CIRCLE_DEAD_SCATTER_UNDER)
            set_square_kind(center_row + row_delta,
                                 center_column + column_delta,
                                 QMAJIK_TERRAIN_WALL, 0);
        if (position_in_bounds(center_row - row_delta,
                                  center_column + column_delta) &&
            rand() % QMAJIK_CIRCLE_DEAD_SCATTER_FACES <
                QMAJIK_CIRCLE_DEAD_SCATTER_UNDER)
            set_square_kind(center_row - row_delta,
                                 center_column + column_delta,
                                 QMAJIK_TERRAIN_WALL, 0);
        if (position_in_bounds(center_row + row_delta,
                                  center_column - column_delta) &&
            rand() % QMAJIK_CIRCLE_DEAD_SCATTER_FACES <
                QMAJIK_CIRCLE_DEAD_SCATTER_UNDER)
            set_square_kind(center_row + row_delta,
                                 center_column - column_delta,
                                 QMAJIK_TERRAIN_WALL, 0);
        if (position_in_bounds(center_row - row_delta,
                                  center_column - column_delta) &&
            rand() % QMAJIK_CIRCLE_DEAD_SCATTER_FACES <
                QMAJIK_CIRCLE_DEAD_SCATTER_UNDER)
            set_square_kind(center_row - row_delta,
                                 center_column - column_delta,
                                 QMAJIK_TERRAIN_WALL, 0);
    }
    return hit_something;
}
