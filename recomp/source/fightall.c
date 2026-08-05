#define QMAJIK_TURBO_CALL_HEADER "cmbcall.h"
#include "qconst.h"
/* Original combat, collision, and map-cell translation unit. */

/*
 * Umbrella for the fightall fragments: each fragment also builds alone,
 * so struct tags and helper names that repeat across fragments are
 * remapped with #define/#undef pairs around every #include to keep this
 * translation unit collision-free.  Aliases like destroy_impacted_source
 * or calculate_impact_mitigation bind a fragment's extern helper to the
 * function that fills that role inside this unit.
 */
#define QMAJIK_COMBAT_TRANSLATION_UNIT

extern char impact_ears_suffix[];
extern char impact_eyes_suffix[];
extern char impact_nose_suffix[];
extern char impact_mouth_suffix[];
extern char impact_orifices_suffix[];

char far *impact_orifice_suffixes[QMAJIK_IMPACT_ORIFICE_COUNT] = {
    impact_ears_suffix,
    impact_eyes_suffix,
    impact_nose_suffix,
    impact_mouth_suffix,
    impact_orifices_suffix
};

#define QMAJIK_IMPACT_TABLE_DEFINED

#define actor_record removal_actor_record
#define effect_record removal_effect_record
#define shared_actor_state_record removal_shared_actor_state_record
#define start_actor_message removal_start_actor_message
#define append_actor_message removal_append_actor_message
#define actor_name removal_actor_name
#include "actorout.c"
#undef shared_actor_state
#undef actor_name
#undef append_actor_message
#undef start_actor_message
#undef shared_actor_state_record
#undef effect_record
#undef actor_record

#define impact_source visible_impact_source
#define destroy_impacted_source remove_actor_record
#include "hitflash.c"
#undef destroy_impacted_source
#undef impact_source
#define handle_negative_source_value remove_actor_record
#include "effhalve.c"
#undef handle_negative_source_value

#define actor_record damage_actor_record
#define shared_actor_state_record damage_shared_actor_state_record
#include "actordmg.c"
#undef shared_actor_state
#undef shared_actor_state_record
#undef actor_record

#define actor_record drain_actor_record
#define actor_resource drain_actor_resource
#define shared_actor_state_record drain_shared_actor_state_record
#include "actdrain.c"
#undef shared_actor_state
#undef shared_actor_state_record
#undef actor_resource
#undef actor_record

#define actor_record smoke_actor_record
#define effect_record smoke_effect_record
#define shared_actor_state_record smoke_shared_actor_state_record
#include "smoke.c"
#undef shared_actor_state
#undef shared_actor_state_record
#undef effect_record
#undef actor_record

#define interaction_prefix actor_prefix
#include "interact.c"
#undef interaction_prefix

#define remote_hit_prefix actor_prefix
#include "weapon.c"
#undef remote_hit_prefix

#define gas_message_prefix actor_prefix
#include "gas.c"
#undef gas_message_prefix

#define actor_record ranged_actor_record
#define effect_is_resisted apply_visible_impact
#include "rangefx.c"
#undef effect_is_resisted
#undef actor_record

#include "itemaura.c"

#define allocated_words combat_allocated_words
#define guarded_record combat_guarded_record
#define positioned_record combat_positioned_record
#define target_detail combat_target_detail
#define targeted_record combat_targeted_record
#define value_record combat_value_record
#define QMAJIK_SEGMENT QMAJIK_SEGMENT_COMBAT
#include "recops.c"
#undef QMAJIK_SEGMENT
#undef value_record
#undef targeted_record
#undef target_detail
#undef positioned_record
#undef guarded_record
#undef allocated_words

#include "effhalf.c"
#include "decay.c"
#include "drift.c"

#define actor_record amount_actor_record
#define effect_record amount_effect_record
#include "countamt.c"
#undef effect_record
#undef actor_record

#define impact_source actor_impact_source
#define calculate_impact_mitigation count_effect_amount
#define impact_subject_prefix actor_prefix
#include "impact.c"
#undef impact_subject_prefix
#undef calculate_impact_mitigation
#undef impact_source
#define collision_underflow remove_actor_record
#include "collide.c"
#undef collision_underflow
#include "misoff.c"

#define actor_record revival_actor_record
#define actor_stats revival_actor_stats
#define shared_actor_state_record revival_shared_actor_state_record
#include "revive.c"
#undef shared_actor_state
#undef shared_actor_state_record
#undef actor_stats
#undef actor_record

#include "chnjoin.c"
#include "fieldgen.c"
#include "mapfield.c"

#define actor_record minimum_actor_record
#include "actmin.c"
#undef actor_record

#define actor_record total_actor_record
#define effect_record total_effect_record
#include "efftotal.c"
#undef effect_record
#undef actor_record

#define fling_actor_effect_total total_actor_effect
#include "flingfx.c"
#undef fling_actor_effect_total

#define actor_record hazard_actor_record
#define effect_record hazard_effect_record
#define shared_actor_record hazard_shared_actor_record
#include "hazard.c"
#undef shared_actor_state
#undef shared_actor_record
#undef effect_record
#undef actor_record

#define collision_actor actor_collision_actor
#define collision_record actor_collision_record
#define collision_statistics actor_collision_statistics
#define collision_shared_state actor_collision_shared_state
#include "actorcol.c"
#undef collision_shared_state
#undef collision_statistics
#undef collision_record
#undef collision_actor

#define map_cell leaf_map_cell
#define map_row leaf_map_row
#define QMAJIK_SEGMENT QMAJIK_SEGMENT_COMBAT
#include "mapleaf.c"
#undef QMAJIK_SEGMENT
#undef map_row
#undef map_cell

#define mapchar_special_cell map_neighborhood_is_walled
#include "mapchar.c"
#undef mapchar_special_cell

#define display_cell tile_display_cell
#define map_cell tile_map_cell
#include "tileupd.c"
#undef map_cell
#undef display_cell

#include "objcell.c"
#include "objglyph.c"
#define age_resistance count_effect_amount
#define choose_age_displacement offset_position
#include "agefx.c"
#undef choose_age_displacement
#undef age_resistance

#define create_move_effect start_item_flight
#define move_actor_minimum_value pace_after_effects
#include "objmove.c"
#undef move_actor_minimum_value
#undef create_move_effect
