#include "qapi.h"
#include "gstate.h"
#include "effects.h"
/* Definition-driven map-field_record construction recovered from MAJIK.EXE. */

enum generated_field_rule {
    GENERATED_FIELD_GUARD_MAGNITUDE = 35,
    GENERATED_FIELD_EVENT_PERIOD = 20,
    GENERATED_FIELD_EVENT_ARGUMENT = 20,
    GENERATED_FIELD_EVENT_CALLBACK = 152
};

#define shared_field_state shared_game_state
extern unsigned char master_variant_table_end;
/* The master variant table (master_variant_table, flat 0x4CA50): master_variant_table_end sits
   right past its 129 33-byte entries, 4257 bytes in. */
#define field_definitions \
    ((qmajik_action_definition far *) \
         (&master_variant_table_end - QMAJIK_MASTER_VARIANT_TABLE_BACK_OFFSET))
#ifndef __clang__
extern int position_in_bounds();
#endif
#ifndef __clang__
extern void far * make_record();
#endif
#ifndef __clang__
extern int insert_node_after();
#endif
#ifndef __clang__
extern int add_node_chain_to_cell();
#endif
#ifndef __clang__
extern int create_event_record();
#endif

/* Raise a field_record on an in-bounds square whose terrain is not kind 3 or 8:
   the field_record record takes its kind and strength from the master-variant
   entry, its magnitude from the trigger, and -- when the entry has an
   on-creature handler -- tag 0x3f1 pointing at it.  Behind it hang a
   kind-0x47 position child (row<<8|column packed), a kind-0x46 child
   tagged 0x413, and a kind-0x45c sight-stopper of the same magnitude.
   The square's record chain takes the lot, the screen cell is marked
   changed, and an upkeep event is queued. */
int generate_map_field(qmajik_pool_record far *source,
                       register int row, int column)
{
    qmajik_pool_record far *field_record;
    qmajik_pool_record far *position;
    qmajik_pool_record far *event;
    int cell_type;
    register int definition;

    if (position_in_bounds(row, column) != 0) {
        definition = source->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK;
        cell_type = shared_field_state.grid[row][column].terrain;
        if (cell_type != QMAJIK_TERRAIN_WALLED &&
            cell_type != QMAJIK_TERRAIN_WALL) {
            /* make_record(kind, strength, magnitude, tag, handler) */
            field_record = make_record(
                field_definitions[definition].effect_kind,
                field_definitions[definition].strength,
                source->magnitude,
                field_definitions[definition].on_creature_handler == 0
                    ? 0 : QMAJIK_TAG_ARRIVAL,
                field_definitions[definition].on_creature_handler);
            field_record->flags |= QMAJIK_RECORD_RUN_CONTINUES;

            position = make_record(QMAJIK_EFFECT_FIELD_POSITION, 0,
                                   row << QMAJIK_FIELD_POSITION_ROW_SHIFT |
                                       column,
                                   0, 0);
            insert_node_after(field_record, position);
            position->flags |= QMAJIK_RECORD_RUN_CONTINUES;

            event = make_record(QMAJIK_EFFECT_GENERATED_FIELD_UPKEEP, 0,
                                GENERATED_FIELD_GUARD_MAGNITUDE,
                                QMAJIK_TAG_FIELD_UPKEEP, 0);
            insert_node_after(position, event);
            event->flags |= QMAJIK_RECORD_RUN_CONTINUES;

            /* kind 0x45c: the sight-stopping record (catalog STOPS_SIGHT) */
            position = make_record(QMAJIK_EFFECT_BLOCKS_CELL, 0,
                                           source->magnitude, 0, 0);
            insert_node_after(event, position);
            add_node_chain_to_cell(row, column, field_record);
            shared_field_state.screen_cells[row][column].flags |=
                QMAJIK_TERRAIN_CHANGED;
            create_event_record(GENERATED_FIELD_EVENT_PERIOD,
                                0, 0, 0, 0, field_record,
                                GENERATED_FIELD_EVENT_ARGUMENT,
                                GENERATED_FIELD_EVENT_CALLBACK, 0);
        }
    }
    return 0;
}
