#include "gstate.h"
/* Whole-map razing pass (release every square's records) recovered from MAJIK.EXE. */

/* One 8-byte grid square (see recomp/NAMING.md): each slot word indexes
   its own list table. The map_cell/map_row/shared_map_state_record tags
   are renamed per-fragment by mapall.c's free_* defines. */
struct map_cell {
    int floor_slot;    /* +0x00: indexes the floor list table at 0x40ACA */
    int creature_slot; /* +0x02: indexes the creature list table at 0x40ACE */
    int room_slot;     /* +0x04: indexes the record list table at 0x40AD2 */
    int terrain;       /* +0x06: square kind (2 marked, 3 walled, 6 plain, 8 carved) */
};

typedef struct map_cell map_row[50];

/* Partial view of the game-state block at DGROUP 0x40570 (see
   recomp/NAMING.md): only the grid pointer is read here. */
struct shared_map_state_record {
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
    map_row far *grid;         /* +0x108: the 100x50 map grid (0x40678) */
};

/* actor_detach_error is the linker's anchor for the list-table region
   at 0x40ACA: +0 the floor lists, +4 the creature lists (0x40ACE), +8
   the record/room lists (0x40AD2). */
extern unsigned char actor_detach_error;
#define shared_map_state \
    (*(struct shared_map_state_record far *)QMAJIK_GAME_DATA_BASE)
#define first_object_table \
    (*(void far * far * far *)&actor_detach_error)
#define second_object_table \
    (*(void far * far * far *)(&actor_detach_error + 8U))
#define third_object_table \
    (*(void far * far * far *)(&actor_detach_error + 4U))
extern int set_cell_kind();
extern int remove_cell_object();
extern int remove_map_cell_link();
extern int update_cell_object_at();
extern void rebuild_related_references(void);

/* Raze the map (MAJIK+0x095AB; the shims' raze_the_map, the mapall TU's
   initialize_map_grid): write the walled kind (3) over every square and
   release whatever hangs off it - the floor chain, the room-slot record
   chain, and the creature entry, each through its own list table - then
   let rebuild_related_references settle what pointed at them. */
int release_all_map_objects(void)
{
    register int row;
    register int column;

    for (row = 0; row < 100; ++row) {
        for (column = 0; column < 50; ++column) {
            set_cell_kind(row, column, 3, 0);
            if (first_object_table[
                    shared_map_state.grid[row][column].floor_slot] != 0)
                remove_cell_object(row, column);
            if (second_object_table[
                    shared_map_state.grid[row][column].room_slot] != 0)
                remove_map_cell_link(row, column);
            if (third_object_table[
                    shared_map_state.grid[row][column].creature_slot] != 0)
                update_cell_object_at(row, column);
        }
    }
    rebuild_related_references();
    return 0;
}
