#include "qapi.h"
#include "gstate.h"
/* Dispatch an effect to the creature or floor item at its encoded target. */

/* One eight-byte grid entry (recomp/NAMING.md grid entry). */
typedef qmajik_index_cell target_grid_cell;
typedef qmajik_index_cell target_grid_row[QMAJIK_MAP_COLUMNS];

/* Contextual name for a canonical effect whose magnitude packs a square. */
typedef qmajik_effect_record encoded_target_effect;

/* Opaque families: this dispatcher passes the pointers without reading them. */
typedef struct target_creature target_creature;
typedef struct target_floor_item target_floor_item;

extern unsigned char floor_list_table;
#define target_map_cells \
    (*(target_grid_row far * far *) \
         (QMAJIK_GAME_DATA_BASE + QMAJIK_GRID_POINTER_OFFSET))
#define target_actor_table \
    (*(target_creature far * far * far *) \
         (&floor_list_table + 4U))
#define target_object_table \
    (*(target_floor_item far * far * far *) \
         &floor_list_table)
#ifndef __clang__
extern int far resolve_item_impact(target_creature far *actor,
                                   void far *item);
#endif
#ifndef __clang__
extern int far apply_mode_four_action(
    void far *owner, target_floor_item far *position);
#endif

/* Deliver a record's effect at the square its magnitude word names:
   a creature standing there takes the impact; failing that, whatever
   lies on the floor list gets the mode-four action. */
int apply_record_at_encoded_position(
    void far *record, encoded_target_effect far *target_effect)
{
    target_creature far *creature;
    target_floor_item far *floor_item;

    if ((creature = target_actor_table[
             target_map_cells[
                 QMAJIK_EFFECT_UNSIGNED_MAGNITUDE(target_effect) &
                     QMAJIK_POSITION_ROW_MASK]
                             [(QMAJIK_EFFECT_UNSIGNED_MAGNITUDE(target_effect) &
                               QMAJIK_POSITION_COLUMN_MASK) >>
                              QMAJIK_POSITION_COLUMN_SHIFT]
                                 .creature]) != 0) {
        resolve_item_impact(creature, record);
    } else {
        if ((floor_item = target_object_table[
                 target_map_cells[
                     QMAJIK_EFFECT_UNSIGNED_MAGNITUDE(target_effect) &
                     QMAJIK_POSITION_ROW_MASK]
                                 [(QMAJIK_EFFECT_UNSIGNED_MAGNITUDE(target_effect) &
                                   QMAJIK_POSITION_COLUMN_MASK) >>
                                  QMAJIK_POSITION_COLUMN_SHIFT]
                                     .floor_list]) != 0)
            apply_mode_four_action(record, floor_item);
    }
    return 0;
}

#undef target_object_table
#undef target_actor_table
#undef target_map_cells
