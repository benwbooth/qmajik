#include "qapi.h"
#include "gstate.h"
/* Map-field creation and fire replacement recovered from MAJIK.EXE. */

enum generated_field_rule {
    GENERATED_FIELD_EXTINGUISH_SCALE = 3
};

/* Preserve unsigned list-table indexes while sharing the canonical grid. */
#define field_cells ((qmajik_index_row far *)shared_game_state.grid)
extern unsigned char floor_list_table;
/* The owner/floor list table at 0x40aca and the creature list table at
   0x40ace (the anchor public sits at 0x40aca). */
#define field_floor_lists \
    (*(qmajik_pool_record far * far * far *)&floor_list_table)
#define field_creature_lists \
    (*(qmajik_actor far * far * far *)(&floor_list_table + 4U))
#ifndef __clang__
extern void far *find_record_by_kind();
#endif
#ifndef __clang__
extern int random_below();
#endif
#ifndef __clang__
extern int detach_and_free_object_run();
#endif
#ifndef __clang__
extern int can_see_coordinate();
#endif
#ifndef __clang__
extern int write_message_line();
#endif
#ifndef QMAJIK_STATUS_TRANSLATION_UNIT
#ifndef __clang__
extern qmajik_pool_record far *allocate_generated_field(
    int kind, int strength, int magnitude, int tag, int handler);
#endif
#ifndef __clang__
extern void link_generated_fields(qmajik_pool_record far *record,
                                  qmajik_pool_record far *following);
#endif
#endif
#ifndef __clang__
extern void add_node_chain_to_cell();
#endif
#ifndef __clang__
extern void apply_pool_immersion();
#endif

#ifndef QMAJIK_NATIVE_DATA_STAT
static char fire_extinguished_message[] = "the fire is extinguished";
#endif

/* On an open-floor square, douse burning records according to the source
   magnitude, then attach a map-field, packed-position and upkeep chain.
   Any creature occupying the square is immersed in the new field. */
int create_map_field(qmajik_pool_record far *source,
                     register int row, register int column)
{
    qmajik_pool_record far *primary_or_matched_record;
    qmajik_pool_record far *position_record;
    qmajik_pool_record far *upkeep_record;
    qmajik_actor far *creature;
    qmajik_pool_record far *cursor;

    if (field_cells[row][column].terrain == QMAJIK_TERRAIN_OCCUPIED) {
        if ((cursor = field_floor_lists[
                 field_cells[row][column].floor_list]) != 0) {
            while (cursor != 0) {
                if ((primary_or_matched_record = find_record_by_kind(
                         cursor->contents, QMAJIK_BURNING_EFFECT)) != 0 &&
                    random_below(QMAJIK_PERCENT_ROLL_FACES) <
                        source->magnitude * GENERATED_FIELD_EXTINGUISH_SCALE) {
                    detach_and_free_object_run(
                        cursor, primary_or_matched_record);
                    if (can_see_coordinate(
                            shared_game_state.hero, row, column) != 0)
                        write_message_line(fire_extinguished_message);
                }
                cursor = cursor->next;
            }
        }

        primary_or_matched_record = allocate_generated_field(
            QMAJIK_EFFECT_MAP_FIELD, 0, source->magnitude,
            QMAJIK_TAG_ARRIVAL, QMAJIK_HANDLER_MAP_FIELD);
        primary_or_matched_record->flags |= QMAJIK_RECORD_RUN_CONTINUES;
        position_record = allocate_generated_field(
            QMAJIK_EFFECT_FIELD_POSITION, 0,
            (row << QMAJIK_FIELD_POSITION_ROW_SHIFT) | column, 0, 0);
        link_generated_fields(primary_or_matched_record, position_record);
        position_record->flags |= QMAJIK_RECORD_RUN_CONTINUES;
        upkeep_record = allocate_generated_field(
            QMAJIK_EFFECT_FIELD_UPKEEP, 0, QMAJIK_FIELD_UPKEEP_MAGNITUDE,
            QMAJIK_TAG_FIELD_UPKEEP, QMAJIK_HANDLER_NONE);
        link_generated_fields(position_record, upkeep_record);
        add_node_chain_to_cell(row, column, primary_or_matched_record);

        if ((creature = field_creature_lists[
                 field_cells[row][column].creature]) != 0)
            apply_pool_immersion(creature, primary_or_matched_record);
    }
    return 0;
}

#undef field_cells
