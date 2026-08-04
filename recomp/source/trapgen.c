#include "gstate.h"
/* Room darkening pass (sinks light records with depth) recovered from MAJIK.EXE. */

/* One 8-byte grid square (see recomp/NAMING.md): the room slot indexes
   the record list table the light record hangs from. */
struct darken_square {
    int floor_slot;         /* +0x00: indexes the floor list table at 0x40ACA */
    int creature_slot;      /* +0x02: indexes the creature list table at 0x40ACE */
    unsigned int room_slot; /* +0x04: indexes the record list table at 0x40AD2 */
    int terrain;            /* +0x06: square kind (6 = plain takes a mark) */
};

typedef struct darken_square darken_square_row[50];

/* Partial view of the game-state block at DGROUP 0x40570 (see
   recomp/NAMING.md): only the grid pointer and the dungeon level are
   read here. */
struct darken_world_state {
    char dgroup_prefix[10];      /* the ten runtime bytes before the first C data object (gstate.h) */
    int chosen_rubble_glyph;     /* +0x0a: the level's rubble glyph word (0x4057A) */
    int view_width;              /* +0x0c: (0x4057C) */
    int view_height;             /* +0x0e: (0x4057E) */
    int column_steps[10];        /* +0x10: per-direction column deltas (0x40580) */
    int row_steps[10];           /* +0x24: per-direction row deltas (0x40594) */
    char direction_ring[40];     /* +0x38: the direction ring pairs mapfeat walks (0x405A8) */
    char glyph_echo[12];         /* +0x60: one-character glyph/echo string; extent undetermined */
    int map_showing;             /* +0x6c: zero until the dungeon view is on screen (0x405DC) */
    char spare_state[0x92];      /* +0x6e: undetermined game-state bytes */
    void far *wipe_tile;         /* +0x100: (0x40670) */
    void far *region_buffer;     /* +0x104: (0x40674) */
    darken_square_row far *grid; /* +0x108: the 100x50 map grid (0x40678) */
    char spare_pointer[4];       /* +0x10c: undetermined (0x4067C) */
    void far *wipe_image;        /* +0x110: (0x40680) */
    int view_top;                /* +0x114: (0x40684) */
    int view_left;               /* +0x116: (0x40686) */
    char spare_words[6];         /* +0x118: undetermined */
    int game_clock;              /* +0x11e: the turn counter (0x4068E) */
    int dungeon_level;           /* +0x120: "DunLev" (0x40690) */
};

/* Partial view of a room's light record (pool record kind 0x25, see
   recomp/NAMING.md) down to the magnitude the darkening sinks. */
struct room_light_record {
    struct room_light_record far *next;     /* +0x00 */
    struct room_light_record far *previous; /* +0x04 */
    unsigned int kind;                      /* +0x08: 0x25, the light kind */
    unsigned int handler;                   /* +0x0a */
    unsigned int flags;                     /* +0x0c */
    unsigned int tag;                       /* +0x0e */
    unsigned int strength;                  /* +0x10 */
    int magnitude;                          /* +0x12: the light level the marks sink */
};

/* trap_world / trap_record_groups are historical names, frozen with the
   fragment's manifest: this pass darkens rooms. trap_record_groups is
   the record list table at 0x40AD2, reached through the list-table
   anchor actor_detach_error (0x40ACA). */
extern unsigned char actor_detach_error;
#define trap_world \
    (*(struct darken_world_state far *)QMAJIK_GAME_DATA_BASE)
#define trap_record_groups \
    (*(struct room_light_record far * far * far *)(&actor_detach_error + 8U))
extern int random_below(int limit);
extern int trap_position_is_valid(int row, int column);
extern void far *find_record_by_key_8();
extern void far *create_word_record();
extern int add_node_chain_to_cell();

/* Darken the dungeon's rooms (MAJIK+0x09C9F; the shims' darken_rooms;
   its one caller only enters past dungeon level twenty). One region per
   twenty levels plus one: each region rolls the whole map for a plain
   (kind 6) base square, then lands regions-times-three marks on plain,
   in-bounds squares within the region's band of the base. A mark finds
   the square's light record - kind 0x25 on the room-slot chain
   (find_record_by_key_8 walks the kind word) - making and attaching an
   empty one when there is none, and sinks its magnitude by 120 per ten
   levels of depth. Both search loops look at square (0,0) before their
   first roll, exactly as the original jumps straight to its tests. */
int generate_level_traps(void)
{
    int base_row;
    int base_column;
    int region;
    int mark;
    struct room_light_record far *light;
    register int row;
    register int column;

    for (region = 0;
         region < trap_world.dungeon_level / 20 + 1;
         region++) {
        base_row = 0;
        base_column = 0;
        while (trap_world.grid[base_row][base_column].terrain != 6) {
            base_row = random_below(96) + 2;
            base_column = random_below(46) + 2;
        }
        for (mark = 0;
             mark < (trap_world.dungeon_level / 20 + 1) * 3;
             mark++) {
            row = 0;
            column = row;
            while (trap_world.grid[row][column].terrain != 6 ||
                   trap_position_is_valid(row, column) == 0) {
                row = trap_world.dungeon_level / 20 + base_row + 1 -
                      random_below((trap_world.dungeon_level / 20 + 1) * 2);
                column = trap_world.dungeon_level / 20 + base_column + 1 -
                         random_below((trap_world.dungeon_level / 20 + 1) * 2);
            }
            if ((light = (struct room_light_record far *)find_record_by_key_8(
                     trap_record_groups[
                         trap_world.grid[row][column].room_slot],
                     0x25)) == 0) {
                light = create_word_record(0x25, 0, 0, 0, 0);
                add_node_chain_to_cell(row, column, light);
            }
            light->magnitude -= (trap_world.dungeon_level / 10) * 120;
        }
    }
    return 0;
}
