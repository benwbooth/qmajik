#include "gstate.h"
/* Random directional terrain walks (corridor mazes and veins) recovered from MAJIK.EXE. */

#ifndef QMAJIK_MAPWALK_COMMON
#define QMAJIK_MAPWALK_COMMON

/* One 8-byte grid square (see recomp/NAMING.md): the walk reads the
   floor slot to find squares with nothing lying on them. */
typedef struct qmajik_map_cell mapwalk_row[QMAJIK_MAP_COLUMNS];

/* Partial view of the game-state block at DGROUP 0x40570 (see
   recomp/NAMING.md): the walks use the step tables, the grid pointer
   and the dungeon level. */
struct mapwalk_shared_state {
    char dgroup_prefix[QMAJIK_DGROUP_PREFIX_BYTES]; /* runtime bytes before the first C data object */
    int chosen_rubble_glyph;   /* +0x0a: the level's rubble glyph word (0x4057A) */
    int view_width;            /* +0x0c: (0x4057C) */
    int view_height;           /* +0x0e: (0x4057E) */
    int column_steps[QMAJIK_DIRECTION_TABLE_ENTRIES];      /* +0x10: per-direction column deltas (0x40580) */
    int row_steps[QMAJIK_DIRECTION_TABLE_ENTRIES];         /* +0x24: per-direction row deltas (0x40594) */
    char direction_ring[QMAJIK_DIRECTION_PAIR_BYTES]; /* +0x38: direction-ring pairs for map generation */
    char glyph_echo[QMAJIK_GLYPH_ECHO_BYTES]; /* +0x60: one-character glyph string */
    char glyph_help_prefix[QMAJIK_GLYPH_HELP_PREFIX_BYTES]; /* +0x62: help-table prefix */
    int map_showing;           /* +0x6c: zero until the dungeon view is on screen (0x405DC) */
    char help_and_message_storage[QMAJIK_HELP_MESSAGE_STORAGE_BYTES];    /* +0x6e: help pointers and message-string storage */
    void far *wipe_tile;       /* +0x100: (0x40670) */
    void far *region_buffer;   /* +0x104: (0x40674) */
    mapwalk_row far *grid;     /* +0x108: the 100x50 map grid (0x40678) */
    char reserved_runtime_pointer[4]; /* +0x10c: mapped pointer slot; no reader recovered */
    void far *wipe_image;      /* +0x110: (0x40680) */
    int view_top;              /* +0x114: (0x40684) */
    int view_left;             /* +0x116: (0x40686) */
    char view_transition_state[QMAJIK_VIEW_TRANSITION_STATE_BYTES];       /* +0x118: view transition words through the scroll margin */
    int game_clock;            /* +0x11e: the turn counter (0x4068E) */
    int dungeon_level;         /* +0x120: "DunLev" (0x40690) */
};

/* floor_list_table is the linker's anchor for the list-table region
   at 0x40ACA; its first far pointer is the floor list table. */
extern unsigned char floor_list_table;
#define mapwalk_shared \
    (*(struct mapwalk_shared_state far *)QMAJIK_GAME_DATA_BASE)
#define mapwalk_object_heads \
    (*(void far * far * far *)&floor_list_table)
extern int rand(void);
extern int mapwalk_random_below(int limit);
extern int matching_cell_near_step(int row, int column,
                                    int direction, int mode);
extern int mark_square();
extern int place_door();

#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_PRIMARY
/* Carve a bouncing corridor maze (MAJIK+0x093B0; the generator's style
   one). From (1,25) it walks runs of d20/level+1 steps, marking each
   square occupied (kind 2) and burying a find (place_door,
   the placer at 1511:000D) one step in 100/200/6000 by depth. Hitting
   the border ends the run and advances the bounce direction through the
   reflection table; after each run the walk alternates between that
   bounce direction and a fresh roll. */
int generate_expanding_map_paths(void)
{
    int step_budget;
    int steps_taken;
    int run_step;
    int direction;
    int run_length;
    int new_column;
    int new_row;
    int bounce_direction;
    int use_bounce;
    int reflection_table[QMAJIK_DIRECTION_TABLE_ENTRIES] = {
        QMAJIK_DIRECTION_CENTER,
        QMAJIK_DIRECTION_EAST,
        QMAJIK_DIRECTION_NORTHEAST,
        QMAJIK_DIRECTION_NORTH,
        QMAJIK_DIRECTION_SOUTHEAST,
        QMAJIK_DIRECTION_SOUTHWEST,
        QMAJIK_DIRECTION_NORTHWEST,
        QMAJIK_DIRECTION_SOUTH,
        QMAJIK_DIRECTION_SOUTHWEST,
        QMAJIK_DIRECTION_WEST
    };
    int find_rarity;
    register int column;
    register int row;

    step_budget = mapwalk_shared.dungeon_level *
                  QMAJIK_PATH_STEPS_PER_LEVEL + QMAJIK_PATH_BASE_STEPS;
    row = QMAJIK_PATH_START_ROW;
    column = QMAJIK_PATH_START_COLUMN;
    if (column > 0 && column < QMAJIK_MAP_COLUMNS)
        mark_square(row, column, 0);
    direction = (mapwalk_random_below(QMAJIK_PATH_INITIAL_DIR_LIMIT) %
                 QMAJIK_VEIN_ALL_DIRECTIONS) *
                QMAJIK_VEIN_ALL_DIRECTIONS;
    run_length = mapwalk_random_below(QMAJIK_PATH_RUN_ROLL_LIMIT) /
                 mapwalk_shared.dungeon_level + 1;
    bounce_direction = QMAJIK_DIRECTION_EAST;
    use_bounce = 1;
    steps_taken = 0;

    while (steps_taken < step_budget) {
        for (run_step = 0;
             run_step < run_length;
             run_step++) {
            new_column = mapwalk_shared.column_steps[direction] + column;
            new_row = mapwalk_shared.row_steps[direction] + row;

            if (new_column == 0 || new_column == QMAJIK_LAST_MAP_COLUMN ||
                new_row == 0 || new_row == QMAJIK_LAST_MAP_ROW) {
                bounce_direction = reflection_table[bounce_direction];
                break;
            }

            column = new_column;
            row = new_row;
            if (column > 0 && column < QMAJIK_MAP_COLUMNS &&
                row > 0 && row < QMAJIK_MAP_ROWS) {
                if (mapwalk_shared.dungeon_level <
                        QMAJIK_SHALLOW_FIND_LEVEL_LIMIT)
                    find_rarity = QMAJIK_SHALLOW_FIND_RARITY;
                else if (mapwalk_shared.dungeon_level <
                             QMAJIK_MIDDLE_FIND_LEVEL_LIMIT)
                    find_rarity = QMAJIK_MIDDLE_FIND_RARITY;
                else
                    find_rarity = QMAJIK_DEEP_FIND_RARITY;

                if (mapwalk_random_below(find_rarity) <
                        QMAJIK_FIND_ROLL_SUCCESS_COUNT &&
                    mapwalk_shared.grid[row][column].terrain != QMAJIK_TERRAIN_PLAIN)
                    place_door(row, column,
                                           mapwalk_shared.dungeon_level);
                mark_square(row, column, 0);
            }
            steps_taken++;
        }

        if (use_bounce) {
            use_bounce = 0;
            direction = bounce_direction;
        } else {
            use_bounce = 1;
            direction = mapwalk_random_below(QMAJIK_PATH_RANDOM_DIR_LIMIT) %
                        QMAJIK_DIRECTION_ROLL_FACES;
        }
        run_length = mapwalk_random_below(QMAJIK_PATH_RUN_ROLL_LIMIT) /
                     mapwalk_shared.dungeon_level + 1;
        steps_taken++;
    }
    return 0;
}
#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_SECONDARY
/* Trace a vein (MAJIK+0x09073; the shims' trace_veins): a self-avoiding
   walk from the grid's centre (50,25) marking squares occupied until
   the budget - level*50+100 unless a count was asked - runs out. Each
   step is probed first (matching_cell_near_step, 0x0C5B3): a blocked step
   marks nothing, re-rolls the direction in the caller's style, and
   still counts. Every seventeenth blocked step in total drops the
   walker onto a random marked square whose floor slot is empty, burying
   a find there when the count was defaulted. A taken step marks the
   square, rolls the level's find rarity (100/200/6000) to bury a find,
   and re-aims three draws in ten. Styles: 1 rook-wise (even
   directions), 2 bishop-wise (odd, middle rerolled), 3 any of the nine
   (middle rerolled). */
int trace_veins(qmajik_map_walk_style style, int requested_marks)
{
    int column;
    int blocked_steps;
    int done;
    int steps;
    int marks_budget;
    int find_rarity;
    register int direction;
    register int row;

    if (requested_marks != 0)
        marks_budget = requested_marks;
    else
        marks_budget = mapwalk_shared.dungeon_level *
                       QMAJIK_VEIN_STEPS_PER_LEVEL +
                       QMAJIK_VEIN_BASE_STEPS;
    steps = 0;
    blocked_steps = 0;
    row = QMAJIK_VEIN_START_ROW;
    column = QMAJIK_VEIN_START_COLUMN;

    switch (style) {
    case QMAJIK_VEIN_ROOK_DIRECTIONS:
        direction = (rand() % QMAJIK_VEIN_DIRECTION_CHOICES) * 2 + 2;
        break;
    case QMAJIK_VEIN_BISHOP_DIRECTIONS:
        do {
        } while ((direction = (rand() % QMAJIK_VEIN_DIRECTION_CHOICES) *
                              2 + 1) == QMAJIK_DIRECTION_CENTER);
        break;
    case QMAJIK_VEIN_ALL_DIRECTIONS:
        do {
        } while ((direction = rand() % QMAJIK_DIRECTION_ROLL_FACES + 1) ==
                 QMAJIK_DIRECTION_CENTER);
        break;
    }

    done = 0;
    while (done == 0) {
        if (matching_cell_near_step(
                row + mapwalk_shared.row_steps[direction],
                column + mapwalk_shared.column_steps[direction],
                direction, QMAJIK_TERRAIN_OCCUPIED) == 1) {
            switch (style) {
            case QMAJIK_VEIN_ROOK_DIRECTIONS:
                direction = (rand() % QMAJIK_VEIN_DIRECTION_CHOICES) * 2 + 2;
                break;
            case QMAJIK_VEIN_BISHOP_DIRECTIONS:
                do {
                } while ((direction =
                              (rand() % QMAJIK_VEIN_DIRECTION_CHOICES) *
                              2 + 1) == QMAJIK_DIRECTION_CENTER);
                break;
            case QMAJIK_VEIN_ALL_DIRECTIONS:
                do {
                } while ((direction =
                              rand() % QMAJIK_DIRECTION_ROLL_FACES + 1) ==
                         QMAJIK_DIRECTION_CENTER);
                break;
            }

            blocked_steps++;
            if (blocked_steps > QMAJIK_VEIN_RELOCATION_AFTER) {
                blocked_steps = 0;
                do {
                    do {
                        row = rand() % QMAJIK_VEIN_RELOCATION_ROWS +
                              QMAJIK_VEIN_RELOCATION_INSET;
                        column = rand() % QMAJIK_VEIN_RELOCATION_COLUMNS +
                                 QMAJIK_VEIN_RELOCATION_INSET;
                    } while (mapwalk_shared.grid[row][column].terrain != QMAJIK_TERRAIN_OCCUPIED);
                } while (mapwalk_object_heads[
                             mapwalk_shared.grid[row][column].floor_list] !=
                         0);

                /* The plain-square guard cannot fail: the drop just
                   required the square to be marked (kind 2). Kept
                   because the original reads it. */
                if (requested_marks == 0 &&
                    mapwalk_shared.grid[row][column].terrain !=
                        QMAJIK_TERRAIN_PLAIN)
                    place_door(row, column,
                                           mapwalk_shared.dungeon_level);
            }
        } else {
            row = mapwalk_shared.row_steps[direction] + row;
            column = mapwalk_shared.column_steps[direction] + column;
            mark_square(row, column, mapwalk_shared.dungeon_level);

            if (mapwalk_shared.dungeon_level <
                    QMAJIK_SHALLOW_FIND_LEVEL_LIMIT)
                find_rarity = QMAJIK_SHALLOW_FIND_RARITY;
            else if (mapwalk_shared.dungeon_level <
                         QMAJIK_MIDDLE_FIND_LEVEL_LIMIT)
                find_rarity = QMAJIK_MIDDLE_FIND_RARITY;
            else
                find_rarity = QMAJIK_DEEP_FIND_RARITY;
            /* Another guard that cannot fail - the square was just
               marked - read and kept all the same. */
            if (mapwalk_random_below(find_rarity) <
                    QMAJIK_FIND_ROLL_SUCCESS_COUNT &&
                mapwalk_shared.grid[row][column].terrain != QMAJIK_TERRAIN_PLAIN)
                place_door(row, column, mapwalk_shared.dungeon_level);

            if (rand() % QMAJIK_VEIN_TURN_ROLL_FACES <=
                    QMAJIK_VEIN_TURN_ROLL_MAXIMUM) {
                switch (style) {
                case QMAJIK_VEIN_ROOK_DIRECTIONS:
                    direction = (rand() % QMAJIK_VEIN_DIRECTION_CHOICES) *
                                2 + 2;
                    break;
                case QMAJIK_VEIN_BISHOP_DIRECTIONS:
                    do {
                    } while ((direction =
                                  (rand() % QMAJIK_VEIN_DIRECTION_CHOICES) *
                                  2 + 1) == QMAJIK_DIRECTION_CENTER);
                    break;
                case QMAJIK_VEIN_ALL_DIRECTIONS:
                    do {
                    } while ((direction =
                                  rand() % QMAJIK_DIRECTION_ROLL_FACES + 1) ==
                             QMAJIK_DIRECTION_CENTER);
                    break;
                }
            }
        }

        steps++;
        if (steps == marks_budget)
            done = 1;
    }
    return 0;
}
#endif
