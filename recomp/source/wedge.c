#include "gstate.h"
/* Bending corridor digger (segment sweeps that shrink as they go) recovered from MAJIK.EXE. */

/* One 8-byte grid square (see recomp/NAMING.md); only the terrain word
   is read here. */
typedef struct qmajik_map_cell wedge_row[QMAJIK_MAP_COLUMNS];

/* Partial view of the game-state block at DGROUP 0x40570 (see
   recomp/NAMING.md): the digger uses the step tables, the grid pointer
   and the dungeon level. */
struct wedge_world_state {
    char dgroup_prefix[10];    /* the ten runtime bytes before the first C data object (gstate.h) */
    int chosen_rubble_glyph;   /* +0x0a: the level's rubble glyph word (0x4057A) */
    int view_width;            /* +0x0c: (0x4057C) */
    int view_height;           /* +0x0e: (0x4057E) */
    int column_steps[QMAJIK_DIRECTION_TABLE_ENTRIES];      /* +0x10: per-direction column deltas (0x40580) */
    int row_steps[QMAJIK_DIRECTION_TABLE_ENTRIES];         /* +0x24: per-direction row deltas (0x40594) */
    char direction_ring[40];   /* +0x38: the direction ring pairs mapfeat walks (0x405A8) */
    char glyph_echo[QMAJIK_GLYPH_ECHO_BYTES]; /* +0x60: one-character glyph string */
    char glyph_help_prefix[QMAJIK_GLYPH_HELP_PREFIX_BYTES]; /* +0x62: help-table prefix */
    int map_showing;           /* +0x6c: zero until the dungeon view is on screen (0x405DC) */
    char help_and_message_storage[QMAJIK_HELP_MESSAGE_STORAGE_BYTES];    /* +0x6e: help pointers and message-string storage */
    void far *wipe_tile;       /* +0x100: (0x40670) */
    void far *region_buffer;   /* +0x104: (0x40674) */
    wedge_row far *grid;       /* +0x108: the 100x50 map grid (0x40678) */
    char reserved_runtime_pointer[4]; /* +0x10c: mapped pointer slot; no reader recovered */
    void far *wipe_image;      /* +0x110: (0x40680) */
    int view_top;              /* +0x114: (0x40684) */
    int view_left;             /* +0x116: (0x40686) */
    char view_transition_state[QMAJIK_VIEW_TRANSITION_STATE_BYTES];       /* +0x118: view transition words through the scroll margin */
    int game_clock;            /* +0x11e: the turn counter (0x4068E) */
    int dungeon_level;         /* +0x120: "DunLev" (0x40690) */
};

/* The corridor sub-direction table (0x409F0, the head of the mapall
   module's data): the direction each segment sweeps for a given digging
   direction. */
#ifdef QMAJIK_NATIVE_DATA_MAP
#define corridor_sweep_directions (*(int near (*)[10])((unsigned char near *)&map_data_base))
#else
int corridor_sweep_directions[10] = {0, 2, 3, 6, 1, 5, 9, 4, 7, 8};
#endif

#define wedge_world \
    (*(struct wedge_world_state far *)QMAJIK_GAME_DATA_BASE)
extern int random_below(int limit);
extern int position_in_bounds(int row, int column);
extern int reset_square();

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
        if (wedge_world.grid[row][column].terrain == QMAJIK_TERRAIN_OCCUPIED)
            hit_something = 1;
        if (wedge_world.grid[row][column].terrain != QMAJIK_TERRAIN_OCCUPIED)
            reset_square(row, column, wedge_world.dungeon_level);
    }

    segment = 0;
    while (segment < segment_count) {
        remaining = segment_reach - segment * 2;
        scan_row = wedge_world.row_steps[sweep_direction] + origin_row;
        scan_column =
            wedge_world.column_steps[sweep_direction] + origin_column;
        while ((remaining -= 2) > 0) {
            if (position_in_bounds(scan_row, scan_column) != 0) {
                if (wedge_world.grid[scan_row][scan_column].terrain == QMAJIK_TERRAIN_OCCUPIED)
                    hit_something = 1;
                if (wedge_world.grid[scan_row][scan_column].terrain != QMAJIK_TERRAIN_OCCUPIED)
                    reset_square(scan_row, scan_column,
                                     wedge_world.dungeon_level);
            }
            scan_row = wedge_world.row_steps[sweep_direction] + scan_row;
            scan_column =
                wedge_world.column_steps[sweep_direction] + scan_column;
        }
        origin_row = wedge_world.row_steps[direction] + origin_row;
        origin_column = wedge_world.column_steps[direction] + origin_column;
        if (position_in_bounds(origin_row, origin_column) == 0)
            break;
        segment++;
    }
    return hit_something;
}
