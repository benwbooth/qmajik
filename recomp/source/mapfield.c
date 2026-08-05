#include "qapi.h"
#include "effects.h"
#include "gstate.h"
/* Definition-linked persistent map-field construction recovered from MAJIK.EXE. */
extern unsigned char master_variant_table_end;
/* The master variant table (master_variant_table, flat 0x4CA50): master_variant_table_end sits
   right past its 129 33-byte entries, 4257 bytes in. */
#define map_field_definitions \
    ((qmajik_action_definition far *) \
         (&master_variant_table_end - \
          QMAJIK_MASTER_VARIANT_TABLE_BACK_OFFSET))
/* A DGROUP word at master_variant_table_end+30899 (flat 0x553A4): the strength the
   caller parks there for the field_record record; no writer in this unit. */
#define map_field_strength \
    (*(int far *)(&master_variant_table_end + \
                  QMAJIK_FIELD_STRENGTH_STATE_OFFSET))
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

/* Raise a kind-0x429 field_record (tag 0x45e, handler 0x11) on an in-bounds
   square whose terrain is not kind 3 or 8, with a kind-0x47 position
   child (row<<8|column packed) and a kind-0x48 child tagged 0x413.  When
   the master-variant entry names a field_record kind, an extra record of that
   kind (tag 0x3f1 to its on-creature handler) hangs off the field_record and
   the field_record's flags gain bit 2.  The square's record chain takes the
   lot, the screen cell is marked changed, and an upkeep event is queued. */
int create_definition_field(qmajik_effect_record far *source,
                            register int row, int column)
{
    qmajik_effect_record far *field_record;
    qmajik_effect_record far *position;
    qmajik_effect_record far *auxiliary;
    int terrain_kind;
    register int definition_index;

    if (position_in_bounds(row, column) != 0) {
        definition_index =
            source->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK;
        terrain_kind = shared_game_state.grid[row][column].terrain;
        if (terrain_kind != QMAJIK_TERRAIN_WALLED &&
            terrain_kind != QMAJIK_TERRAIN_WALL) {
            /* make_record(kind, strength, magnitude, tag, handler) */
            field_record = make_record(QMAJIK_EFFECT_MAP_FIELD,
                                map_field_strength,
                                source->magnitude,
                                QMAJIK_TAG_MAP_FIELD,
                                QMAJIK_HANDLER_MAP_FIELD);
            field_record->flags |= QMAJIK_RECORD_RUN_CONTINUES;

            position = make_record(
                QMAJIK_EFFECT_FIELD_POSITION, 0,
                row << QMAJIK_FIELD_POSITION_ROW_SHIFT | column, 0, 0);
            insert_node_after(field_record, position);
            position->flags |= QMAJIK_RECORD_RUN_CONTINUES;

            auxiliary = make_record(QMAJIK_EFFECT_FIELD_UPKEEP, 0,
                                    QMAJIK_FIELD_UPKEEP_MAGNITUDE,
                                    QMAJIK_TAG_FIELD_UPKEEP, 0);
            insert_node_after(position, auxiliary);

            if (map_field_definitions[definition_index].effect_kind != 0) {
                auxiliary = make_record(
                    map_field_definitions[definition_index].effect_kind,
                    map_field_definitions[definition_index].strength,
                    source->magnitude,
                    QMAJIK_TAG_FIELD_CREATURE_EFFECT,
                    map_field_definitions[definition_index]
                        .on_creature_handler);
                auxiliary->flags |= QMAJIK_RECORD_RUN_CONTINUES;
                insert_node_after(field_record, auxiliary);
                field_record->flags |= QMAJIK_RECORD_HAS_AUXILIARY;
            }

            add_node_chain_to_cell(row, column, field_record);
            shared_game_state.screen_cells[row][column].flags |=
                QMAJIK_TERRAIN_CHANGED;
            create_event_record(QMAJIK_FIELD_EVENT_DELAY, 0, 0, 0, 0,
                                field_record, QMAJIK_FIELD_EVENT_INTERVAL,
                                QMAJIK_HANDLER_FIELD_UPKEEP, 0);
        }
    }
    return 0;
}
