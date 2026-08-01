/* Random directional terrain walk recovered from MAJIK.EXE. */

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

extern struct mapwalk_shared_state mapwalk_shared;
extern void far * far *mapwalk_object_heads;
extern int mapwalk_random(void);
extern int mapwalk_random_below(int limit);
extern int mapwalk_position_blocked(int row, int column,
                                    int direction, int mode);
extern void mark_mapwalk_position(int row, int column, int level);
extern void create_mapwalk_feature(int row, int column, int level);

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
        mark_mapwalk_position(row, column, 0);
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
                    create_mapwalk_feature(row, column,
                                           mapwalk_shared.level);
                mark_mapwalk_position(row, column, 0);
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
        direction = (mapwalk_random() % 4) * 2 + 2;
        break;
    case 2:
        do {
        } while ((direction = (mapwalk_random() % 4) * 2 + 1) == 5);
        break;
    case 3:
        do {
        } while ((direction = mapwalk_random() % 9 + 1) == 5);
        break;
    }

    done = 0;
    while (done == 0) {
        if (mapwalk_position_blocked(
                row + mapwalk_shared.row_delta[direction],
                column + mapwalk_shared.column_delta[direction],
                direction, 2) == 1) {
            switch (direction_mode) {
            case 1:
                direction = (mapwalk_random() % 4) * 2 + 2;
                break;
            case 2:
                do {
                } while ((direction = (mapwalk_random() % 4) * 2 + 1) == 5);
                break;
            case 3:
                do {
                } while ((direction = mapwalk_random() % 9 + 1) == 5);
                break;
            }

            failures++;
            if (failures > 16) {
                failures = 0;
                do {
                    do {
                        row = mapwalk_random() % 96 + 2;
                        column = mapwalk_random() % 46 + 2;
                    } while (mapwalk_shared.map[row][column].kind != 2);
                } while (mapwalk_object_heads[
                             mapwalk_shared.map[row][column].object_list] !=
                         0);

                if (requested_steps == 0 &&
                    mapwalk_shared.map[row][column].kind != 6)
                    create_mapwalk_feature(row, column,
                                           mapwalk_shared.level);
            }
        } else {
            row = mapwalk_shared.row_delta[direction] + row;
            column = mapwalk_shared.column_delta[direction] + column;
            mark_mapwalk_position(row, column, mapwalk_shared.level);

            if (mapwalk_shared.level < 10)
                feature_limit = 100;
            else if (mapwalk_shared.level < 20)
                feature_limit = 200;
            else
                feature_limit = 6000;
            if (mapwalk_random_below(feature_limit) < 2 &&
                mapwalk_shared.map[row][column].kind != 6)
                create_mapwalk_feature(row, column, mapwalk_shared.level);

            if (mapwalk_random() % 10 <= 2) {
                switch (direction_mode) {
                case 1:
                    direction = (mapwalk_random() % 4) * 2 + 2;
                    break;
                case 2:
                    do {
                    } while ((direction =
                                  (mapwalk_random() % 4) * 2 + 1) == 5);
                    break;
                case 3:
                    do {
                    } while ((direction = mapwalk_random() % 9 + 1) == 5);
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
