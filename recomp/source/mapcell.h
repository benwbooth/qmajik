#ifndef QMAJIK_MAP_CELL_INTERNALS_H
#define QMAJIK_MAP_CELL_INTERNALS_H

/* Pointer-bearing slot in the floor, creature, and record list tables. */
struct object_slot {
    void far *object;
};

#define map_object_grid \
    (*(qmajik_map_grid_row far * far *) \
        (QMAJIK_GAME_DATA_BASE + QMAJIK_GRID_POINTER_OFFSET))
#define object_slots QMAJIK_FLOOR_SLOT_TABLE(struct object_slot)
#define middle_slots QMAJIK_CREATURE_SLOT_TABLE(struct object_slot)
#define link_slots QMAJIK_RECORD_SLOT_TABLE(struct object_slot)

int remove_cell_object(int row, int column);

#endif
