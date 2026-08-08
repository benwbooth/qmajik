/*
 * Private storage definitions for mapall.c: map-generation text.
 *
 * This file is included exactly once, at the original declaration
 * position in its owning translation unit.  Keeping the definitions
 * there preserves Turbo C data order and linker relocations.  Raw bytes
 * remain only where the executable image has not yet been decoded into
 * trustworthy field-level semantics.  Do not include this file elsewhere.
 */
/* ===== Begin inlined source: MAPTEXT.C ===== */
/* Map messages in their original data-segment order. */
#include "maprdata.h"
QMAJIK_DECLARE_NATIVE_MAP_REFLECTION_TEMPLATE(
    map_border_reflection_template)
map_message_data_layout map_message_data = {
    {
        0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    },
};

char map_wall_collision_text[] = "You run into the wall!";
char map_closed_door_text[] = "The door is closed!";
char map_triggered_trap_text[] = "A trap went off!";
char map_cell_group_error_text[] = "noMa";
char map_cell_object_group_error_text[] = "noMi";
char map_misc_group_error_text[] = "noMm";
/* ===== End inlined source: MAPTEXT.C ===== */
