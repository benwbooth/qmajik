#ifndef QMAJIK_STATUS_UI_TYPES_H
#define QMAJIK_STATUS_UI_TYPES_H

#include "gstate.h"

/* One actor state/mode mask and its master-definition display name. */
typedef struct qmajik_status_flag_condition {
    unsigned int mask;
    unsigned int descriptor;
} qmajik_status_flag_condition;

extern char status_title[];
extern char status_current_maximum[];
extern char status_continue[];
extern char status_row_format[];
extern char status_species_format[];
extern char status_disguise_species[];
extern char status_type_format[];
extern char status_disguise_type[];
extern char status_level_format[];
extern char status_alignment_format[];
extern char status_condition_label[];
extern char status_wrapped_format[];
extern char status_hungry[];
#define status_comma (status_wrapped_format + 2)

extern char status_name_strength[];
extern char status_name_dexterity[];
extern char status_name_constitution[];
extern char status_name_intelligence[];
extern char status_name_wisdom[];
extern char status_name_charisma[];
extern char status_name_to_hit[];
extern char status_name_to_damage[];
extern char status_name_hit_points[];
extern char status_name_mana[];
extern char status_name_speed[];
extern char status_name_seeing[];

extern char far *status_stat_names[STATUS_STAT_ROW_COUNT];
extern unsigned int status_attribute_keys[STATUS_ATTRIBUTE_ROW_COUNT];
extern unsigned int status_effect_keys[STATUS_EFFECT_CONDITION_COUNT];
extern qmajik_status_flag_condition
    status_flag_conditions[STATUS_FLAG_CONDITION_COUNT];
extern unsigned int
    status_effect_descriptors[STATUS_EFFECT_CONDITION_COUNT];

#endif
