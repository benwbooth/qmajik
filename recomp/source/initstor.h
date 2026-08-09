/*
 * Private storage definitions for gameinit.c: startup state and initialization tables.
 *
 * This file is included exactly once, at the original declaration
 * position in its owning translation unit.  Keeping the definitions
 * there preserves Turbo C data order and linker relocations.  Raw bytes
 * remain only where the executable image has not yet been decoded into
 * trustworthy field-level semantics.  Do not include this file elsewhere.
 */
/* ===== Begin inlined source: INITDATA.C ===== */
/* Relocation-aware startup state recovered from MAJIK.EXE. */
#include "qconst.h"

#include "inittext.h"
qmajik_game_state_record shared_game_state = {
    QMAJIK_RUBBLE_GLYPH,
    QMAJIK_VIEW_COLUMNS,
    QMAJIK_VIEW_ROWS,
    /* Numpad column deltas. */
    {
        0, 1, 1, 1, 0, 0, 0, -1, -1, -1,
    },
    /* Numpad row deltas. */
    {
        0, -1, 0, 1, -1, 0, 1, -1, 0, 1,
    },
    /* Numpad direction reached by turning left and right. */
    {
        {0, 0}, {2, 4}, {3, 1}, {6, 2}, {1, 7},
        {5, 5}, {9, 3}, {4, 8}, {7, 9}, {8, 6},
    },
    {0},                         /* glyph echo */
    10,                          /* calendar ticks */
    23,                          /* calendar hour */
    14,                          /* calendar day */
    0,                           /* calendar month */
    1000,                        /* calendar year */
    0,                           /* map display initially disabled */
    {
        {
            startup_arrow_key_help,
            startup_quit_command,
            startup_pickup_command,
            startup_cast_command,
            startup_inventory_command,
            startup_put_in_pack_command,
            startup_get_from_pack_command,
            startup_wear_command,
            startup_takeoff_command,
            startup_quaff_command,
            startup_zap_command,
            startup_eat_command,
            startup_run_command,
            startup_wait_command,
            startup_help_command,
            startup_operate_command,
            startup_move_map_command,
            startup_center_screen_command,
            startup_yell_command,
            startup_options_command,
            startup_equipment_command,
            startup_drop_command,
            startup_throw_command,
            startup_examine_command,
            startup_search_command,
            startup_bash_command,
            startup_downstairs_command,
            startup_upstairs_command,
            startup_parley_command,
            startup_disarm_command,
            startup_kick_command,
            startup_jump_command,
            startup_name_command,
            startup_commune_command,
            startup_weight_command,
            startup_status_command,
        }
    },
    0,                           /* mutable runtime state and pointers */
};
/* ===== End inlined source: INITDATA.C ===== */
