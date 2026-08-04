#include "gstate.h"
/* Random directional terrain walks (corridor mazes and veins) recovered from MAJIK.EXE. */

#ifndef QMAJIK_MAPWALK_COMMON
#define QMAJIK_MAPWALK_COMMON

/* One 8-byte grid square (see recomp/NAMING.md): the walk reads the
   floor slot to find squares with nothing lying on them. */
struct mapwalk_cell {
    int floor_slot;    /* +0x00: indexes the floor list table at 0x40ACA */
    int creature_slot; /* +0x02: indexes the creature list table at 0x40ACE */
    int room_slot;     /* +0x04: indexes the record list table at 0x40AD2 */
    int terrain;       /* +0x06: square kind (2 marked, 3 walled, 6 plain, 8 carved) */
};

typedef struct mapwalk_cell mapwalk_row[50];

/* Partial view of the game-state block at DGROUP 0x40570 (see
   recomp/NAMING.md): the walks use the step tables, the grid pointer
   and the dungeon level. */
struct mapwalk_shared_state {
    char dgroup_prefix[10];    /* the ten runtime bytes before the first C data object (gstate.h) */
    int chosen_rubble_glyph;   /* +0x0a: the level's rubble glyph word (0x4057A) */
    int view_width;            /* +0x0c: (0x4057C) */
    int view_height;           /* +0x0e: (0x4057E) */
    int column_steps[10];      /* +0x10: per-direction column deltas (0x40580) */
    int row_steps[10];         /* +0x24: per-direction row deltas (0x40594) */
    char direction_ring[40];   /* +0x38: the direction ring pairs mapfeat walks (0x405A8) */
    char glyph_echo[12];       /* +0x60: one-character glyph/echo string; extent undetermined */
    int map_showing;           /* +0x6c: zero until the dungeon view is on screen (0x405DC) */
    char spare_state[0x92];    /* +0x6e: undetermined game-state bytes */
    void far *wipe_tile;       /* +0x100: (0x40670) */
    void far *region_buffer;   /* +0x104: (0x40674) */
    mapwalk_row far *grid;     /* +0x108: the 100x50 map grid (0x40678) */
    char spare_pointer[4];     /* +0x10c: undetermined (0x4067C) */
    void far *wipe_image;      /* +0x110: (0x40680) */
    int view_top;              /* +0x114: (0x40684) */
    int view_left;             /* +0x116: (0x40686) */
    char spare_words[6];       /* +0x118: undetermined */
    int game_clock;            /* +0x11e: the turn counter (0x4068E) */
    int dungeon_level;         /* +0x120: "DunLev" (0x40690) */
};

/* actor_detach_error is the linker's anchor for the list-table region
   at 0x40ACA; its first far pointer is the floor list table. */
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
/* Carve a bouncing corridor maze (MAJIK+0x093B0; the generator's style
   one). From (1,25) it walks runs of d20/level+1 steps, marking each
   square occupied (kind 2) and burying a find (populate_terrain_cell,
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
    int reflection_table[10] = {5, 6, 9, 8, 3, 1, 7, 2, 1, 4};
    int find_rarity;
    register int column;
    register int row;

    step_budget = mapwalk_shared.dungeon_level * 30 + 10;
    row = 1;
    column = 25;
    if (column > 0 && column < 50)
        set_cell_state(row, column, 0);
    direction = (mapwalk_random_below(0x12) % 3) * 3;
    run_length = mapwalk_random_below(0x14) / mapwalk_shared.dungeon_level + 1;
    bounce_direction = 6;
    use_bounce = 1;
    steps_taken = 0;

    while (steps_taken < step_budget) {
        for (run_step = 0;
             run_step < run_length;
             run_step++) {
            new_column = mapwalk_shared.column_steps[direction] + column;
            new_row = mapwalk_shared.row_steps[direction] + row;

            if (new_column == 0 || new_column == 49 ||
                new_row == 0 || new_row == 99) {
                bounce_direction = reflection_table[bounce_direction];
                break;
            }

            column = new_column;
            row = new_row;
            if (column > 0 && column < 50 &&
                row > 0 && row < 100) {
                if (mapwalk_shared.dungeon_level < 10)
                    find_rarity = 100;
                else if (mapwalk_shared.dungeon_level < 20)
                    find_rarity = 200;
                else
                    find_rarity = 6000;

                if (mapwalk_random_below(find_rarity) < 2 &&
                    mapwalk_shared.grid[row][column].terrain != 6)
                    populate_terrain_cell(row, column,
                                           mapwalk_shared.dungeon_level);
                set_cell_state(row, column, 0);
            }
            steps_taken++;
        }

        if (use_bounce) {
            use_bounce = 0;
            direction = bounce_direction;
        } else {
            use_bounce = 1;
            direction = mapwalk_random_below(0x51) % 9;
        }
        run_length = mapwalk_random_below(0x14) / mapwalk_shared.dungeon_level + 1;
        steps_taken++;
    }
    return 0;
}
#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == 2
/* Trace a vein (MAJIK+0x09073; the shims' trace_veins): a self-avoiding
   walk from the grid's centre (50,25) marking squares occupied until
   the budget - level*50+100 unless a count was asked - runs out. Each
   step is probed first (adjacent_cell_matches, 0x0C5B3): a blocked step
   marks nothing, re-rolls the direction in the caller's style, and
   still counts. Every seventeenth blocked step in total drops the
   walker onto a random marked square whose floor slot is empty, burying
   a find there when the count was defaulted. A taken step marks the
   square, rolls the level's find rarity (100/200/6000) to bury a find,
   and re-aims three draws in ten. Styles: 1 rook-wise (even
   directions), 2 bishop-wise (odd, middle rerolled), 3 any of the nine
   (middle rerolled). */
int generate_directional_mapwalk(int style, int requested_marks)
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
        marks_budget = mapwalk_shared.dungeon_level * 50 + 100;
    steps = 0;
    blocked_steps = 0;
    row = 50;
    column = 25;

    switch (style) {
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
                row + mapwalk_shared.row_steps[direction],
                column + mapwalk_shared.column_steps[direction],
                direction, 2) == 1) {
            switch (style) {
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

            blocked_steps++;
            if (blocked_steps > 16) {
                blocked_steps = 0;
                do {
                    do {
                        row = rand() % 96 + 2;
                        column = rand() % 46 + 2;
                    } while (mapwalk_shared.grid[row][column].terrain != 2);
                } while (mapwalk_object_heads[
                             mapwalk_shared.grid[row][column].floor_slot] !=
                         0);

                /* The plain-square guard cannot fail: the drop just
                   required the square to be marked (kind 2). Kept
                   because the original reads it. */
                if (requested_marks == 0 &&
                    mapwalk_shared.grid[row][column].terrain != 6)
                    populate_terrain_cell(row, column,
                                           mapwalk_shared.dungeon_level);
            }
        } else {
            row = mapwalk_shared.row_steps[direction] + row;
            column = mapwalk_shared.column_steps[direction] + column;
            set_cell_state(row, column, mapwalk_shared.dungeon_level);

            if (mapwalk_shared.dungeon_level < 10)
                find_rarity = 100;
            else if (mapwalk_shared.dungeon_level < 20)
                find_rarity = 200;
            else
                find_rarity = 6000;
            /* Another guard that cannot fail - the square was just
               marked - read and kept all the same. */
            if (mapwalk_random_below(find_rarity) < 2 &&
                mapwalk_shared.grid[row][column].terrain != 6)
                populate_terrain_cell(row, column, mapwalk_shared.dungeon_level);

            if (rand() % 10 <= 2) {
                switch (style) {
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

        steps++;
        if (steps == marks_budget)
            done = 1;
    }
    return 0;
}
#endif
