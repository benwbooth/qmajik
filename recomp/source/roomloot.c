#include "gstate.h"
#include "qconst.h"
/* Enclosure room stocked with seven made things, recovered from MAJIK.EXE. */

/* Partial view of an item record (see recomp/NAMING.md) down to the
   flags word this file sets. */
struct room_loot_item {
    struct room_loot_item far *next;     /* +0x00 */
    struct room_loot_item far *previous; /* +0x04 */
    unsigned int level;      /* +0x08: the clamped level the factory fills */
    unsigned char quality;   /* +0x0a: 0 = plain default */
    unsigned char appearance;/* +0x0b: copied from the descriptor */
    unsigned char grade;     /* +0x0c: copied from the descriptor */
    unsigned char row;       /* +0x0d: the square it lies on */
    unsigned char column;    /* +0x0e */
    unsigned char variant;   /* +0x0f: variant within the kind's table */
    unsigned int flags;      /* +0x10: item flags; shop-stock bit set here */
};

/* Partial view of the game-state block at DGROUP 0x40570 (see
   recomp/NAMING.md): only the dungeon level is read here. The
   spawn_shared_state tag is shared with another recovered unit. */
struct enclosure_world_state {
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
    void far *grid;            /* +0x108: the 100x50 map grid (0x40678) */
    char reserved_runtime_pointer[4]; /* +0x10c: mapped pointer slot; no reader recovered */
    void far *wipe_image;      /* +0x110: (0x40680) */
    int view_top;              /* +0x114: (0x40684) */
    int view_left;             /* +0x116: (0x40686) */
    char view_transition_state[QMAJIK_VIEW_TRANSITION_STATE_BYTES];       /* +0x118: view transition words through the scroll margin */
    int game_clock;            /* +0x11e: the turn counter (0x4068E) */
    int dungeon_level;         /* +0x120: "DunLev" (0x40690) */
};

#define enclosure_world \
    (*(struct enclosure_world_state far *)QMAJIK_GAME_DATA_BASE)
extern int position_is_open(int row, int column);
extern int fatal_error();
extern int wall_enclosure(int row, int column, int entrance_side);
extern void create_level_cell_entity(int row, int column);
extern int random_below(int upper);
extern void far *manufacture_item();
extern int place_on_map();

/* "bds1": a leftover debug marker the give-up path prints. */
#ifdef QMAJIK_NATIVE_DATA_MAP
#define invalid_spawn_position ((char near *)&map_data_base + 212)
#else
char invalid_spawn_position[] = "bds1";
#endif

/* Build a walled enclosure room and stock it with seven made things
   (the mapall TU's carve_room_and_populate, the generator's shape nine
   past level seven). The centre must be in bounds or the give-up path
   runs. One d7 picks what the room holds - class 6, class 5, or class 1
   with a fixed kind (14, 0, or 8; the maker chooses when it is -1) -
   and seven of it are made at the dungeon level by the maker
   (manufacture_item: class, kind, variant, level, and two choices
   left to it), flagged as shop stock, and set down on open
   squares rolled within four rows and three columns of the centre. */
int stock_enclosure_room(row, column)
int row;
int column;
{
    int room_result_or_item_index;
    int candidate_row;
    int candidate_column;
    struct room_loot_item far *loot_item;
    register int item_class;
    register int item_kind;

    if (position_is_open(row, column) == 0)
        fatal_error(invalid_spawn_position);
    room_result_or_item_index = wall_enclosure(row, column, 0);
    create_level_cell_entity(row, column);

    /* The rolls four and five share one branch: kind < 5 || kind < 6
       is the original's redundant test, kept as written. */
    item_class = random_below(QMAJIK_ENCLOSURE_CONTENT_ROLL_FACES);
    item_kind = QMAJIK_RANDOM_CHOICE;
    if (item_class < QMAJIK_ENCLOSURE_FIRST_ROLL_LIMIT)
        item_class = QMAJIK_ENCLOSURE_FIRST_ITEM_CLASS;
    else if (item_class < QMAJIK_ENCLOSURE_SECOND_ROLL_LIMIT)
        item_class = QMAJIK_ENCLOSURE_SECOND_ITEM_CLASS;
    else if (item_class < QMAJIK_ENCLOSURE_THIRD_ROLL_LIMIT)
        item_class = QMAJIK_ENCLOSURE_FIXED_ITEM_CLASS;
    else if (item_class < QMAJIK_ENCLOSURE_FOURTH_ROLL_LIMIT ||
             item_class < QMAJIK_ENCLOSURE_FIFTH_ROLL_LIMIT) {
        item_class = QMAJIK_ENCLOSURE_FIXED_ITEM_CLASS;
        item_kind = QMAJIK_ENCLOSURE_FIRST_FIXED_KIND;
    } else if (item_class < QMAJIK_ENCLOSURE_SIXTH_ROLL_LIMIT) {
        item_class = QMAJIK_ENCLOSURE_FIXED_ITEM_CLASS;
        item_kind = QMAJIK_ENCLOSURE_SECOND_FIXED_KIND;
    } else if (item_class < QMAJIK_ENCLOSURE_SEVENTH_ROLL_LIMIT) {
        item_class = QMAJIK_ENCLOSURE_FIXED_ITEM_CLASS;
        item_kind = QMAJIK_ENCLOSURE_THIRD_FIXED_KIND;
    }

    for (room_result_or_item_index = 0;
         room_result_or_item_index < QMAJIK_ENCLOSURE_ITEM_COUNT;
         ++room_result_or_item_index) {
        loot_item = manufacture_item(item_class, item_kind,
                                     QMAJIK_RANDOM_CHOICE,
                                     enclosure_world.dungeon_level,
                                     QMAJIK_RANDOM_CHOICE,
                                     QMAJIK_RANDOM_CHOICE);
        if (loot_item != 0) {
            loot_item->flags |= QMAJIK_ITEM_SHOP_STOCK;
            candidate_row =
                (QMAJIK_ENCLOSURE_ROW_RADIUS -
                 random_below(QMAJIK_ENCLOSURE_ROW_ROLL_FACES)) + row;
            candidate_column =
                (column + QMAJIK_ENCLOSURE_COLUMN_RADIUS) -
                random_below(QMAJIK_ENCLOSURE_COLUMN_ROLL_FACES);
            while (position_is_open(candidate_row,
                                    candidate_column) == 0) {
                candidate_row =
                    (QMAJIK_ENCLOSURE_ROW_RADIUS -
                     random_below(QMAJIK_ENCLOSURE_ROW_ROLL_FACES)) + row;
                candidate_column =
                    (QMAJIK_ENCLOSURE_COLUMN_RADIUS -
                     random_below(QMAJIK_ENCLOSURE_COLUMN_ROLL_FACES)) +
                    column;
            }
            place_on_map(candidate_row, candidate_column, loot_item);
        }
    }
    return 0;
}

#undef enclosure_world
