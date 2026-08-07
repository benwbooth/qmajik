/*
 * Private storage definitions for mapall.c: map-generation runtime state and map messages.
 *
 * This file is included exactly once, at the original declaration
 * position in its owning translation unit.  Keeping the definitions
 * there preserves Turbo C data order and linker relocations.  Raw bytes
 * remain only where the executable image has not yet been decoded into
 * trustworthy field-level semantics.  Do not include this file elsewhere.
 */
/* ===== Begin inlined source: MAPRDATA.C ===== */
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
/* ===== End inlined source: MAPRDATA.C ===== */
