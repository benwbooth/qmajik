#include "gstate.h"
/* Random directional terrain walk recovered from MAJIK.EXE. */

#ifndef QMAJIK_MAPWALK_COMMON
#define QMAJIK_MAPWALK_COMMON

struct mapwalk_cell {
    int object_list;
    char unused_02[4];
    int kind;
};

typedef struct mapwalk_cell mapwalk_row[50];

struct mapwalk_shared_state {
    char unused_0000[0x10];
    int column_delta[10];
    int row_delta[10];
    char unused_0038[0xd0];
    mapwalk_row far *map;
    char unused_010c[0x14];
    int level;
};

extern unsigned char actor_detach_error;
#define mapwalk_shared \
    (*(struct mapwalk_shared_state far *)QMAJIK_GAME_DATA_BASE)
#define mapwalk_object_heads \
    (*(void far * far * far *)&actor_detach_error)
extern int rand(void);
extern int mapwalk_random_below(int limit);
extern int adjacent_cell_matches(int row, int column,
                                    int direction, int mode);
extern int set_cell_state();
extern int populate_terrain_cell();

#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == 1
int generate_expanding_map_paths(void)
{
    int outer_limit;
    int outer_counter;
    int inner_counter;
    int direction;
    int run_length;
    int new_column;
    int new_row;
    int reflected_direction;
    int toggle;
    int reflection_table[10] = {5, 6, 9, 8, 3, 1, 7, 2, 1, 4};
    int feature_limit;
    register int column;
    register int row;

    outer_limit = mapwalk_shared.level * 30 + 10;
    row = 1;
    column = 25;
    if (column > 0 && column < 50)
        set_cell_state(row, column, 0);
    direction = (mapwalk_random_below(0x12) % 3) * 3;
    run_length = mapwalk_random_below(0x14) / mapwalk_shared.level + 1;
    reflected_direction = 6;
    toggle = 1;
    outer_counter = 0;

    while (outer_counter < outer_limit) {
        for (inner_counter = 0;
             inner_counter < run_length;
             inner_counter++) {
            new_column = mapwalk_shared.column_delta[direction] + column;
            new_row = mapwalk_shared.row_delta[direction] + row;

            if (new_column == 0 || new_column == 49 ||
                new_row == 0 || new_row == 99) {
                reflected_direction = reflection_table[reflected_direction];
                break;
            }

            column = new_column;
            row = new_row;
            if (column > 0 && column < 50 &&
                row > 0 && row < 100) {
                if (mapwalk_shared.level < 10)
                    feature_limit = 100;
                else if (mapwalk_shared.level < 20)
                    feature_limit = 200;
                else
                    feature_limit = 6000;

                if (mapwalk_random_below(feature_limit) < 2 &&
                    mapwalk_shared.map[row][column].kind != 6)
                    populate_terrain_cell(row, column,
                                           mapwalk_shared.level);
                set_cell_state(row, column, 0);
            }
            outer_counter++;
        }

        if (toggle) {
            toggle = 0;
            direction = reflected_direction;
        } else {
            toggle = 1;
            direction = mapwalk_random_below(0x51) % 9;
        }
        run_length = mapwalk_random_below(0x14) / mapwalk_shared.level + 1;
        outer_counter++;
    }
    return 0;
}
#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == 2
int generate_directional_mapwalk(int direction_mode, int requested_steps)
{
    int column;
    int failures;
    int done;
    int steps_done;
    int steps_limit;
    int feature_limit;
    register int direction;
    register int row;

    if (requested_steps != 0)
        steps_limit = requested_steps;
    else
        steps_limit = mapwalk_shared.level * 50 + 100;
    steps_done = 0;
    failures = 0;
    row = 50;
    column = 25;

    switch (direction_mode) {
    case 1:
        direction = (rand() % 4) * 2 + 2;
        break;
    case 2:
        do {
        } while ((direction = (rand() % 4) * 2 + 1) == 5);
        break;
    case 3:
        do {
        } while ((direction = rand() % 9 + 1) == 5);
        break;
    }

    done = 0;
    while (done == 0) {
        if (adjacent_cell_matches(
                row + mapwalk_shared.row_delta[direction],
                column + mapwalk_shared.column_delta[direction],
                direction, 2) == 1) {
            switch (direction_mode) {
            case 1:
                direction = (rand() % 4) * 2 + 2;
                break;
            case 2:
                do {
                } while ((direction = (rand() % 4) * 2 + 1) == 5);
                break;
            case 3:
                do {
                } while ((direction = rand() % 9 + 1) == 5);
                break;
            }

            failures++;
            if (failures > 16) {
                failures = 0;
                do {
                    do {
                        row = rand() % 96 + 2;
                        column = rand() % 46 + 2;
                    } while (mapwalk_shared.map[row][column].kind != 2);
                } while (mapwalk_object_heads[
                             mapwalk_shared.map[row][column].object_list] !=
                         0);

                if (requested_steps == 0 &&
                    mapwalk_shared.map[row][column].kind != 6)
                    populate_terrain_cell(row, column,
                                           mapwalk_shared.level);
            }
        } else {
            row = mapwalk_shared.row_delta[direction] + row;
            column = mapwalk_shared.column_delta[direction] + column;
            set_cell_state(row, column, mapwalk_shared.level);

            if (mapwalk_shared.level < 10)
                feature_limit = 100;
            else if (mapwalk_shared.level < 20)
                feature_limit = 200;
            else
                feature_limit = 6000;
            if (mapwalk_random_below(feature_limit) < 2 &&
                mapwalk_shared.map[row][column].kind != 6)
                populate_terrain_cell(row, column, mapwalk_shared.level);

            if (rand() % 10 <= 2) {
                switch (direction_mode) {
                case 1:
                    direction = (rand() % 4) * 2 + 2;
                    break;
                case 2:
                    do {
                    } while ((direction =
                                  (rand() % 4) * 2 + 1) == 5);
                    break;
                case 3:
                    do {
                    } while ((direction = rand() % 9 + 1) == 5);
                    break;
                }
            }
        }

        steps_done++;
        if (steps_done == steps_limit)
            done = 1;
    }
    return 0;
}
#endif
