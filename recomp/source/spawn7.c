#include "gstate.h"
/* Enclosure room stocked with seven made things, recovered from MAJIK.EXE. */

/* Partial view of an item record (see recomp/NAMING.md) down to the
   flags word this file sets. */
struct spawned_item_record {
    struct spawned_item_record far *next;     /* +0x00 */
    struct spawned_item_record far *previous; /* +0x04 */
    unsigned int level;      /* +0x08: the clamped level the factory fills */
    unsigned char quality;   /* +0x0a: 0 = plain default */
    unsigned char appearance;/* +0x0b: copied from the descriptor */
    unsigned char grade;     /* +0x0c: copied from the descriptor */
    unsigned char row;       /* +0x0d: the square it lies on */
    unsigned char column;    /* +0x0e */
    unsigned char variant;   /* +0x0f: variant within the kind's table */
    unsigned int flags;      /* +0x10: item flags; bit 4 is set on everything made here */
};

/* Partial view of the game-state block at DGROUP 0x40570 (see
   recomp/NAMING.md): only the dungeon level is read here. The
   spawn_shared_state tag is shared with another recovered unit. */
struct spawn_shared_state {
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
    void far *grid;            /* +0x108: the 100x50 map grid (0x40678) */
    char spare_pointer[4];     /* +0x10c: undetermined (0x4067C) */
    void far *wipe_image;      /* +0x110: (0x40680) */
    int view_top;              /* +0x114: (0x40684) */
    int view_left;             /* +0x116: (0x40686) */
    char spare_words[6];       /* +0x118: undetermined */
    int game_clock;            /* +0x11e: the turn counter (0x4068E) */
    int dungeon_level;         /* +0x120: "DunLev" (0x40690) */
};

#define shared_spawn_state \
    (*(struct spawn_shared_state far *)QMAJIK_GAME_DATA_BASE)
extern int position_is_open(int row, int column);
extern int fatal_error();
extern int transform_map_area(int row, int column, int entrance_side);
extern void create_level_cell_entity(int row, int column);
extern int random_below(int upper);
extern void far *create_generated_actor();
extern int place_map_object();

/* "bds1": a leftover debug marker the give-up path prints. */
#ifdef QMAJIK_NATIVE_DATA_MAP
#define invalid_spawn_position ((char near *)&nd001 + 212)
#else
char invalid_spawn_position[] = "bds1";
#endif

/* Build a walled enclosure room and stock it with seven made things
   (the mapall TU's carve_room_and_populate, the generator's shape nine
   past level seven). The centre must be in bounds or the give-up path
   runs. One d7 picks what the room holds - class 6, class 5, or class 1
   with a fixed kind (14, 0, or 8; the maker chooses when it is -1) -
   and seven of it are made at the dungeon level by the maker
   (create_generated_actor: class, kind, variant, level, and two choices
   left to it), flagged with item-flag bit 4, and set down on open
   squares rolled within four rows and three columns of the centre. */
int spawn_seven_records(row, column)
int row;
int column;
{
    int index;
    int candidate_row;
    int candidate_column;
    struct spawned_item_record far *record;
    register int item_class;
    register int item_kind;

    if (position_is_open(row, column) == 0)
        fatal_error(invalid_spawn_position);
    index = transform_map_area(row, column, 0);
    create_level_cell_entity(row, column);

    /* The rolls four and five share one branch: kind < 5 || kind < 6
       is the original's redundant test, kept as written. */
    item_class = random_below(7);
    item_kind = -1;
    if (item_class < 2)
        item_class = 6;
    else if (item_class < 3)
        item_class = 5;
    else if (item_class < 4)
        item_class = 1;
    else if (item_class < 5 || item_class < 6) {
        item_class = 1;
        item_kind = 14;
    } else if (item_class < 7) {
        item_class = 1;
        item_kind = 0;
    } else if (item_class < 8) {
        item_class = 1;
        item_kind = 8;
    }

    for (index = 0; index < 7; ++index) {
        record = create_generated_actor(item_class, item_kind, -1,
                                     shared_spawn_state.dungeon_level, -1, -1);
        if (record != 0) {
            record->flags |= 4;
            candidate_row = (4 - random_below(8)) + row;
            candidate_column = (column + 3) - random_below(6);
            while (position_is_open(candidate_row,
                                    candidate_column) == 0) {
                candidate_row = (4 - random_below(8)) + row;
                candidate_column = (3 - random_below(6)) + column;
            }
            place_map_object(candidate_row, candidate_column, record);
        }
    }
    return 0;
}
