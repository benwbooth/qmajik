#include "qapi.h"
#include "gstate.h"
#include "qconst.h"
/* Enclosure room stocked with seven made things, recovered from MAJIK.EXE. */

typedef qmajik_item room_loot_item;

/* Partial view of the game-state block at DGROUP 0x40570 (see
   recomp/NAMING.md): only the dungeon level is read here. The
   spawn_shared_state tag is shared with another recovered unit. */

#ifndef __clang__
extern int position_is_open(int row, int column);
#endif
#ifndef __clang__
extern int fatal_error();
#endif
#ifndef __clang__
extern int wall_enclosure(int row, int column, int entrance_side);
#endif
#ifndef __clang__
extern void create_level_cell_entity(int row, int column);
#endif
#ifndef __clang__
extern int random_below(int upper);
#endif
#ifndef __clang__
extern void far *manufacture_item();
#endif
#ifndef __clang__
extern int place_on_map();
#endif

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
    room_loot_item far *loot_item;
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
                                     shared_game_state.dungeon_level,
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
