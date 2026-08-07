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
/* Byte literals serialize the original data image; pointer-slot ordinals
   are stable evidence labels, and every pointer remains a linker fixup. */
typedef struct movement_and_startup_data_layout
    movement_and_startup_data_layout;
extern movement_and_startup_data_layout movement_and_startup_data;
#include "inittext.h"
struct movement_and_startup_data_layout {
    /* Direction deltas and movement-table words used by startup/gameplay. */
    unsigned char movement_table[74];
    /* The original table is an ordered catalog of startup command strings. */
    char far *startup_command_text[36];
    unsigned char startup_runtime_state[72];
};
movement_and_startup_data_layout movement_and_startup_data = {
    {
        0x00, 0x00, 0xff, 0xff, 0x00, 0x00, 0x01, 0x00, 0xff, 0xff, 0x00, 0x00, 0x01, 0x00, 0xff, 0xff,
        0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x02, 0x00, 0x04, 0x00, 0x03, 0x00, 0x01, 0x00,
        0x06, 0x00, 0x02, 0x00, 0x01, 0x00, 0x07, 0x00, 0x05, 0x00, 0x05, 0x00, 0x09, 0x00, 0x03, 0x00,
        0x04, 0x00, 0x08, 0x00, 0x07, 0x00, 0x09, 0x00, 0x08, 0x00, 0x06, 0x00, 0x00, 0x00, 0x0a, 0x00,
        0x17, 0x00, 0x0e, 0x00, 0x00, 0x00, 0xe8, 0x03, 0x00, 0x00,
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
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    },
};
/* ===== End inlined source: INITDATA.C ===== */
