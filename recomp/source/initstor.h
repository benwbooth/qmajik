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
/* Relocation-aware movement and startup data recovered from MAJIK.EXE. */
#include "qconst.h"

enum qmajik_startup_data_layout {
    QMAJIK_STARTUP_COMMAND_METADATA_WORDS = 27,
    QMAJIK_STARTUP_COMMAND_TEXT_COUNT = 36,
    QMAJIK_STARTUP_RUNTIME_STATE_BYTES = 72
};

/* The first twenty bytes are the row half of the ten-entry keypad movement
   table.  The following twenty-seven words are startup command metadata;
   their consumers use the table as words, so keeping them word-typed makes
   the endian/layout contract explicit. */
typedef struct qmajik_startup_navigation_data {
    int direction_rows[QMAJIK_DIRECTION_TABLE_ENTRIES];
    int command_metadata[QMAJIK_STARTUP_COMMAND_METADATA_WORDS];
} qmajik_startup_navigation_data;

typedef struct movement_and_startup_data_layout
    movement_and_startup_data_layout;
extern movement_and_startup_data_layout movement_and_startup_data;
#include "inittext.h"
struct movement_and_startup_data_layout {
    qmajik_startup_navigation_data navigation;
    /* Ordered catalog of startup command strings, in original link order. */
    char far *startup_command_text[QMAJIK_STARTUP_COMMAND_TEXT_COUNT];
    /* Zeroed allocator/runtime workspace reserved by the startup module. */
    unsigned char startup_runtime_state[QMAJIK_STARTUP_RUNTIME_STATE_BYTES];
};
movement_and_startup_data_layout movement_and_startup_data = {
    {
        {
            0, -1, 0, 1, -1, 0, 1, -1, 0, 1,
        },
        {
            0, 0, 2, 4, 3, 1, 6, 2, 1, 7, 5, 5, 9, 3,
            4, 8, 7, 9, 8, 6, 0, 10, 23, 14, 0, 1000, 0,
        },
    },
    (void far *)&startup_arrow_key_help,
    (void far *)&startup_quit_command,
    (void far *)&startup_pickup_command,
    (void far *)&startup_cast_command,
    (void far *)&startup_inventory_command,
    (void far *)&startup_put_in_pack_command,
    (void far *)&startup_get_from_pack_command,
    (void far *)&startup_wear_command,
    (void far *)&startup_takeoff_command,
    (void far *)&startup_quaff_command,
    (void far *)&startup_zap_command,
    (void far *)&startup_eat_command,
    (void far *)&startup_run_command,
    (void far *)&startup_wait_command,
    (void far *)&startup_help_command,
    (void far *)&startup_operate_command,
    (void far *)&startup_move_map_command,
    (void far *)&startup_center_screen_command,
    (void far *)&startup_yell_command,
    (void far *)&startup_options_command,
    (void far *)&startup_equipment_command,
    (void far *)&startup_drop_command,
    (void far *)&startup_throw_command,
    (void far *)&startup_examine_command,
    (void far *)&startup_search_command,
    (void far *)&startup_bash_command,
    (void far *)&startup_downstairs_command,
    (void far *)&startup_upstairs_command,
    (void far *)&startup_parley_command,
    (void far *)&startup_disarm_command,
    (void far *)&startup_kick_command,
    (void far *)&startup_jump_command,
    (void far *)&startup_name_command,
    (void far *)&startup_commune_command,
    (void far *)&startup_weight_command,
    (void far *)&startup_status_command,
    {
        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0,
    },
};
/* ===== End inlined source: INITDATA.C ===== */
