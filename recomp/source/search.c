#include "qapi.h"
#include "gstate.h"
/* Hidden-object search command. Recovered from MAJIK.EXE. */
/* S search-for-hidden-objects keyboard action recovered from MAJIK.EXE. */

/* One 8-byte grid entry (catalog 9). */
typedef qmajik_index_cell search_map_row[QMAJIK_MAP_COLUMNS];

/* One screen cell: glyph plus change/seen flag bits. */
typedef struct qmajik_display_cell search_visibility_row[QMAJIK_MAP_COLUMNS];

extern unsigned char movement_and_startup_data;
extern unsigned char floor_list_table;
#define search_column_delta ((int far *)(&movement_and_startup_data - 20))
#define search_row_delta ((int far *)(&movement_and_startup_data))
#define search_map \
    (*(search_map_row far * far *)(QMAJIK_GAME_DATA_BASE + QMAJIK_GRID_POINTER_OFFSET))
#define search_visibility \
    (*(search_visibility_row far * far *) \
         (QMAJIK_GAME_DATA_BASE + QMAJIK_TERRAIN_POINTER_OFFSET))
#define glyph_object_lists \
    (*(qmajik_item far * far * far *)&floor_list_table)

#ifndef __clang__
extern int position_in_bounds(int row, int column);
#endif
#ifndef __clang__
extern int total_actor_effect(void far *actor, int requested_tag,
                              int base_value);
#endif
#ifndef __clang__
extern int random_below(int upper);
#endif
#ifndef QMAJIK_ACTION2_TRANSLATION_UNIT
#ifndef __clang__
extern void far *find_record_by_kind(void far *records, int kind);
#endif
#endif
#ifndef __clang__
extern int write_message_line(char far *message);
#endif
#ifndef __clang__
extern int update_actor_rest(qmajik_actor far *actor);
#endif

#ifdef QMAJIK_COMMAND_DATA_OWNER
#define search_found_message ((char near *)&command_message_data + 669)
#else
static char search_found_message[] = "you discover something hidden";
#endif

/* Roll agility plus intelligence, including their effect totals, against
   a percentage roll for each adjacent square. Success clears every
   concealed-item marker there and requests a redraw. Always costs a turn. */
int search_surroundings(qmajik_actor far *actor)
{
    qmajik_item far *object;
    qmajik_pool_record far *effect;
    int column;
    register int direction;
    register int row;

    for (direction = QMAJIK_DIRECTION_SOUTHWEST;
         direction < QMAJIK_DIRECTION_TABLE_ENTRIES; ++direction) {
        if (direction == QMAJIK_DIRECTION_CENTER)
            continue;
        row = actor->row + search_row_delta[direction];
        column = actor->column + search_column_delta[direction];
        if (position_in_bounds(row, column) != 0 &&
            (object = glyph_object_lists[
                search_map[row][column].floor_list]) != 0) {
            if (random_below(QMAJIK_PERCENT_ROLL_FACES) <
                total_actor_effect(actor, QMAJIK_TAG_DEXTERITY,
                    actor->stats->base_stats[
                        QMAJIK_AGILITY_BASE_STAT_INDEX]) +
                total_actor_effect(actor, QMAJIK_TAG_INTELLIGENCE,
                    actor->stats->base_stats[
                        QMAJIK_INTELLIGENCE_BASE_STAT_INDEX])) {
                while (object != 0) {
                    effect = find_record_by_kind(
                        object->effects, QMAJIK_EFFECT_CONCEALED_ITEM);
                    if (effect != 0) {
                        effect->kind = 0;
                        effect->tag = 0;
                        write_message_line(search_found_message);
                        search_visibility[row][column].flags |=
                            QMAJIK_TERRAIN_CHANGED;
                    }
                    object = object->next;
                }
            }
        }
    }
    update_actor_rest(actor);
    return 1;
}

#undef glyph_object_lists
#undef search_visibility
#undef search_map
#undef search_row_delta
#undef search_column_delta
