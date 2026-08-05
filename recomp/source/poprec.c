#include "gstate.h"
/* Floor-scatter record chains laid on open squares, recovered from MAJIK.EXE. */

extern int random_below(int limit);
extern void far *make_record();
extern void insert_node_after(qmajik_pool_record far *predecessor,
                              qmajik_pool_record far *inserted_record);
extern int add_node_chain_to_cell();
extern void create_chained_cell_entity(int row, int column);

/* Scatter three-record chains over twenty-five open-floor squares (the
   mapall TU's scatter_random_object_groups; run for the rare
   floor-scatter maps only). Each chain - built by make_record
   with (kind, strength, magnitude, tag, handler) - is a kind-0x429
   record (tag 0x45E, handler 0x11, magnitude d10), a kind-0x47 record
   whose magnitude packs the square as (row << 8) | column, and a
   kind-0x48 record with magnitude 0xA7 and the guard tag 0x413; the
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
                                        QMAJIK_TAG_MAP_FIELD, 0x11);
        primary_record->flags |= 1;
        position_record = make_record(0x47, 0,
                                         (row << 8) | column, 0, 0);
        insert_node_after(primary_record, position_record);
        position_record->flags |= 1;
        guard_record = make_record(0x48, 0, 0xa7, 0x413, 0);
        insert_node_after(position_record, guard_record);
        add_node_chain_to_cell(row, column, primary_record);

        if (shared_game_state.dungeon_level > 20 && random_below(20) < 10)
            create_chained_cell_entity(row, column);
    }
    return 0;
}
