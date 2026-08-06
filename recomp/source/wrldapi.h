#ifndef QMAJIK_WRLDAPI_H
#define QMAJIK_WRLDAPI_H

#include "apitypes.h"

/* Canonical C89 declarations for world data and item definitions. */
QMAJIK_ATTACH_EFFECT_RETURN attach_item_effect();
char far * format_item_display_name();
int apply_material_reaction QMAJIK_CALL_PARAMS((qmajik_actor far *actor, qmajik_item far *source, int amount));
int attach_generation_record();
int check_gem_win_condition();
int clear_bytes();
int count_entries_within_rank();
int count_groups_within_rank();
int count_paired_entries();
int count_table_entries();
int drop_hoard();
int inspect_current_cell(qmajik_item far *object, long unused_transition_mode);
int no_op_item_factory_callback();
int place_door();
int populate_generated_items();
int position_of_group();
int randomize_text QMAJIK_CALL_PARAMS((char far *text));
qmajik_item far * manufacture_item();
qmajik_item far * manufacture_spell_library();
unsigned int map_cell_glyph();

#endif
