#include "qapi.h"
#include "gstate.h"
/* Empty-cell item creation and occupant notification recovered from MAJIK.EXE. */

enum empty_cell_item_rule {
    EMPTY_CELL_ITEM_CLASS = 8,
    EMPTY_CELL_ITEM_KIND = 0,
    EMPTY_CELL_ITEM_VARIANT = 1,
    EMPTY_CELL_HERO_LIST_SLOT = 24,
    EMPTY_CELL_OTHER_LIST_SLOT = 21
};

extern unsigned char floor_list_table;
#define cellmake_item_groups \
    (*(qmajik_item far * far * far *)&floor_list_table)
#define cellmake_actor_groups \
    (*(qmajik_actor far * far * far *)(&floor_list_table + 4U))

/* Create a class-8 item at the square unless one carrying a kind-0x93
   effect already lies there (list index 0x18 when the hero is acting,
   0x15 otherwise), then run the new item's 0x45e records for an acting
   occupant and its 0x3f1 (arrival) records for any occupant. */
int create_item_in_empty_cell(qmajik_pool_record far *source,
                              int row, int column)
{
    qmajik_item far *item;
    qmajik_actor far *actor;

    item = cellmake_item_groups[
        shared_game_state.grid[row][column].floor_list];
    while (item != 0) {
        if (find_record_by_kind(
                item->effects, QMAJIK_EFFECT_ACTIVE_CELL_VALUE) != 0)
            return 0;
        item = item->next;
    }

    if (shared_game_state.focus_actor == shared_game_state.hero) {
        item = manufacture_item(
            EMPTY_CELL_ITEM_CLASS, EMPTY_CELL_ITEM_KIND,
            EMPTY_CELL_ITEM_VARIANT, source->magnitude,
            QMAJIK_RANDOM_CHOICE, EMPTY_CELL_HERO_LIST_SLOT);
    } else {
        item = manufacture_item(
            EMPTY_CELL_ITEM_CLASS, EMPTY_CELL_ITEM_KIND,
            EMPTY_CELL_ITEM_VARIANT, source->magnitude,
            QMAJIK_RANDOM_CHOICE, EMPTY_CELL_OTHER_LIST_SLOT);
    }
    add_object_chain_to_cell(row, column, item);

    actor = cellmake_actor_groups[
        shared_game_state.grid[row][column].creature];
    if (actor != 0 && shared_game_state.hero == actor)
        any_effect_handles(item->effects, QMAJIK_TAG_MAP_FIELD, actor);
    if (actor != 0)
        any_effect_handles(item->effects, QMAJIK_TAG_ARRIVAL, actor);
    return 1;
}


#undef cellmake_actor_groups
#undef cellmake_item_groups
