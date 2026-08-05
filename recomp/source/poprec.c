#include "qapi.h"
#include "gstate.h"
/* Floor-scatter record chains laid on open squares, recovered from MAJIK.EXE. */

#ifndef __clang__
extern int random_below(int limit);
#endif
#ifndef __clang__
extern void far *make_record();
#endif
#ifndef __clang__
extern void insert_node_after(qmajik_pool_record far *predecessor,
                              qmajik_pool_record far *inserted_record);
#endif
#ifndef __clang__
extern int add_node_chain_to_cell();
#endif
#ifndef __clang__
extern void create_chained_cell_entity(int row, int column);
#endif

/* Scatter three-record chains over twenty-five open-floor squares (the
   mapall TU's scatter_random_object_groups; run for the rare
   floor-scatter maps only). Each chain - built by make_record
   with (kind, strength, magnitude, tag, handler) - is a map-field
   record (tag QMAJIK_TAG_MAP_FIELD, map-field handler, magnitude d10), a
   position record
   whose magnitude packs the square as (row << 8) | column, and a
   field-upkeep record with the recovered upkeep magnitude and tag; the
   first two get their low flag bit set as they attach. Past dungeon
   level twenty, half the squares also get a chained cell entity. */
int populate_random_linked_records()
{
    qmajik_pool_record far *primary_record;
    qmajik_pool_record far *position_record;
    qmajik_pool_record far *guard_record;
    int index;
    register int row;
    register int column;

    for (index = 0; index < 25; ++index) {
        do {
            row = random_below(98) + 1;
            column = random_below(48) + 1;
        } while (shared_game_state.grid[row][column].terrain != QMAJIK_TERRAIN_OCCUPIED);

        primary_record = make_record(QMAJIK_EFFECT_MAP_FIELD, 0, random_below(10),
                                        QMAJIK_TAG_MAP_FIELD,
                                        QMAJIK_HANDLER_MAP_FIELD);
        primary_record->flags |= QMAJIK_RECORD_RUN_CONTINUES;
        position_record = make_record(QMAJIK_EFFECT_FIELD_POSITION, 0,
                                         (row << QMAJIK_FIELD_POSITION_ROW_SHIFT) |
                                             column, 0, 0);
        insert_node_after(primary_record, position_record);
        position_record->flags |= QMAJIK_RECORD_RUN_CONTINUES;
        guard_record = make_record(
            QMAJIK_EFFECT_FIELD_UPKEEP, 0, QMAJIK_FIELD_UPKEEP_MAGNITUDE,
            QMAJIK_TAG_FIELD_UPKEEP, 0);
        insert_node_after(position_record, guard_record);
        add_node_chain_to_cell(row, column, primary_record);

        if (shared_game_state.dungeon_level > 20 && random_below(20) < 10)
            create_chained_cell_entity(row, column);
    }
    return 0;
}
