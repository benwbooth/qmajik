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
            (char far *)startup_arrow_key_help,
            (char far *)startup_quit_command,
            (char far *)startup_pickup_command,
            (char far *)startup_cast_command,
            (char far *)startup_inventory_command,
            (char far *)startup_put_in_pack_command,
            (char far *)startup_get_from_pack_command,
            (char far *)startup_wear_command,
            (char far *)startup_takeoff_command,
            (char far *)startup_quaff_command,
            (char far *)startup_zap_command,
            (char far *)startup_eat_command,
            (char far *)startup_run_command,
            (char far *)startup_wait_command,
            (char far *)startup_help_command,
            (char far *)startup_operate_command,
            (char far *)startup_move_map_command,
            (char far *)startup_center_screen_command,
            (char far *)startup_yell_command,
            (char far *)startup_options_command,
            (char far *)startup_equipment_command,
            (char far *)startup_drop_command,
            (char far *)startup_throw_command,
            (char far *)startup_examine_command,
            (char far *)startup_search_command,
            (char far *)startup_bash_command,
            (char far *)startup_downstairs_command,
            (char far *)startup_upstairs_command,
            (char far *)startup_parley_command,
            (char far *)startup_disarm_command,
            (char far *)startup_kick_command,
            (char far *)startup_jump_command,
            (char far *)startup_name_command,
            (char far *)startup_commune_command,
            (char far *)startup_weight_command,
            (char far *)startup_status_command,
        }
    },
    0,                           /* mutable runtime state and pointers */
};
/* ===== End inlined source: INITDATA.C ===== */
