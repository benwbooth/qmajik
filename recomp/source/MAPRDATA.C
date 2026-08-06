/* Relocation-aware map runtime data recovered from MAJIK.EXE. */
/* Byte literals serialize the original data image; pointer-slot ordinals
   are stable evidence labels, and every pointer remains a linker fixup. */
#include "maprdata.h"
map_runtime_data_layout map_runtime_data = {
    {
        0x00, 0x00, 0x02, 0x00, 0x03, 0x00, 0x06, 0x00, 0x01, 0x00, 0x05, 0x00, 0x09, 0x00, 0x04, 0x00,
        0x07, 0x00, 0x08, 0x00, 0x00, 0x00,
    },
    (void far *)map_wall_collision_text,
    (void far *)map_closed_door_text,
    (void far *)map_triggered_trap_text,
    (void far *)map_cell_group_error_text,
    (void far *)map_cell_object_group_error_text,
    (void far *)map_misc_group_error_text,
};
