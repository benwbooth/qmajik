/*
 * Private storage definitions for mapall.c: map-generation runtime state and map messages.
 *
 * This file is included exactly once, at the original declaration
 * position in its owning translation unit.  Keeping the definitions
 * there preserves Turbo C data order and linker relocations.  Do not include
 * this file elsewhere.
 */
/* ===== Begin inlined source: MAPRDATA.C ===== */
/* Relocation-aware map runtime data recovered from MAJIK.EXE. */
/* Every initialized value is expressed through the semantic fields declared
   by map_runtime_data_layout; the string pointers remain linker fixups. */
#include "maprdata.h"
map_runtime_data_layout map_runtime_data = {
    {
        0, 2, 3, 6, 1, 5, 9, 4, 7, 8
    },
    0,
    map_wall_collision_text,
    map_closed_door_text,
    map_triggered_trap_text,
    map_cell_group_error_text,
    map_cell_object_group_error_text,
    map_misc_group_error_text
};
/* ===== End inlined source: MAPRDATA.C ===== */
