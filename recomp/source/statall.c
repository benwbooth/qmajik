#define QMAJIK_TURBO_CALL_HEADER "stacall.h"
#include "qapi.h"
#include "qconst.h"
/* Original actor-status and map-effect translation unit. */

#include "statdata.c"


#define actor_record resist_actor_record
#define effect_record resist_effect_record
#define status_record resist_status_record
#include "resist.c"
#undef status_record
#undef effect_record
#undef actor_record

#define allocated_words effect_allocated_words
#define guarded_record word_guarded_record
#define positioned_record word_positioned_record
#define target_detail word_target_detail
#define targeted_record word_targeted_record
#define value_record word_value_record
#define QMAJIK_SEGMENT QMAJIK_SEGMENT_STATUS_EFFECTS
#define QMAJIK_PART QMAJIK_PART_PRIMARY
#include "recops.c"
#undef QMAJIK_PART
#undef QMAJIK_SEGMENT
#undef value_record
#undef targeted_record
#undef target_detail
#undef positioned_record
#undef guarded_record
#undef allocated_words

#define QMAJIK_SEGMENT QMAJIK_SEGMENT_STATUS_EFFECTS
#define QMAJIK_PART QMAJIK_PART_PRIMARY
#include "coreutil.c"
#undef QMAJIK_PART
#undef QMAJIK_SEGMENT

#include "effins.c"
#include "linkins.c"
#include "blink.c"

#define actor_record healing_actor_record
#define effect_record healing_effect_record
#define status_record healing_status_record
#define shared_actor_state_record healing_shared_actor_state_record
#include "healhurt.c"
#undef shared_actor_state
#undef shared_actor_state_record
#undef status_record
#undef effect_record
#undef actor_record

#define amount_record scaled_amount_record
#define shared_actor_state_record scaled_shared_actor_state_record
#include "lightdrp.c"
#undef shared_actor_state
#undef shared_actor_state_record
#undef amount_record

#define create_blessing_effect make_record
#define link_blessing_effects insert_node_after
#define blink_blessing_position blink_map_position
#include "blessing.c"
#undef blink_blessing_position
#undef link_blessing_effects
#undef create_blessing_effect
#include "intox.c"

#define actor_record restore_actor_record
#define shared_actor_state_record restore_shared_actor_state_record
#define source_effect restore_source_effect
#include "restore.c"
#undef source_effect
#undef shared_actor_state
#undef shared_actor_state_record
#undef actor_record

#define create_curseapp_record make_record
#define link_curseapp_records insert_node_after
#define mark_curseapp_position blink_map_position
#include "curseapp.c"
#undef mark_curseapp_position
#undef link_curseapp_records
#undef create_curseapp_record
#include "paralyze.c"
#define actor_resists_effect effect_resistance_succeeds
#include "resmsg.c"
#undef actor_resists_effect

#define actor_record flinch_actor_record
#define effect_record flinch_effect_record
#define shared_actor_state_record flinch_shared_actor_state_record
#include "flinch.c"
#undef shared_actor_state
#undef shared_actor_state_record
#undef effect_record
#undef actor_record

#define handle_spoken_command handle_resistance_message
#include "spellfx.c"
#undef handle_spoken_command

#define actor_record fleeing_actor_record
#define action_record fleeing_action_record
#define shared_actor_state_record fleeing_shared_actor_state_record
#include "flee.c"
#undef shared_actor_state
#undef shared_actor_state_record
#undef action_record
#undef actor_record

#define actor_record fear_action_actor_record
#define source_effect fear_action_source_effect
#define shared_actor_state_record fear_action_shared_actor_state_record
#include "scareact.c"
#undef shared_actor_state
#undef shared_actor_state_record
#undef source_effect
#undef actor_record

#define actor_record flee_gate_actor_record
#define start_actor_fleeing create_directional_fear_action
#include "fleechk.c"
#undef start_actor_fleeing
#undef actor_record

#include "charm.c"
#include "wandconf.c"

#define actor_record spirit_actor_record
#include "spirit.c"
#undef actor_record

#include "regen.c"

#define QMAJIK_SEGMENT QMAJIK_SEGMENT_STATUS_EFFECTS
#define QMAJIK_PART QMAJIK_PART_SECONDARY
#include "coreutil.c"
#undef QMAJIK_PART
#undef QMAJIK_SEGMENT

#define actor_record displaced_actor_record
#define shared_actor_state_record displaced_shared_actor_state_record
#include "flnchawy.c"
#undef shared_actor_state
#undef shared_actor_state_record
#undef actor_record

#define allocate_generated_field make_record
#define link_generated_fields insert_node_after
#include "fieldnew.c"
#undef link_generated_fields
#undef allocate_generated_field
#define QMAJIK_SEGMENT QMAJIK_SEGMENT_STATUS_EFFECTS
#include "gridcalc.c"
#undef QMAJIK_SEGMENT

#define actor_record rank_actor_record
#define source_effect rank_source_effect
#define shared_actor_state_record rank_shared_actor_state_record
#define place_map_glyph blink_map_position
#include "ranklink.c"
#undef place_map_glyph
#undef shared_actor_state
#undef shared_actor_state_record
#undef source_effect
#undef actor_record

#include "sensitiv.c"
#define QMAJIK_SEGMENT QMAJIK_SEGMENT_STATUS_EFFECTS
#include "gamewrap.c"
#undef QMAJIK_SEGMENT
#define create_light_record make_record
#define link_light_records insert_node_after
#include "lightfx.c"
#undef link_light_records
#undef create_light_record

#define actor_record message_actor_record
#define effect_record message_effect_record
#define shared_actor_state_record message_shared_actor_state_record
#include "effmsg.c"
#undef shared_actor_state
#undef shared_actor_state_record
#undef effect_record
#undef actor_record

#define amount_record cell_amount_record
#define map_cell cell_amount_map_cell
#define map_row cell_amount_map_row
#define source_record cell_amount_source_record
#define shared_map_state_record cell_amount_shared_map_state_record
#include "cellamt.c"
#undef shared_map_state
#undef shared_map_state_record
#undef source_record
#undef map_row
#undef map_cell
#undef amount_record

#define actor_record silence_actor_record
#define effect_record silence_effect_record
#define map_cell silence_map_cell
#define map_row silence_map_row
#define source_record silence_source_record
#define shared_map_state_record silence_shared_map_state_record
#include "silence.c"
#undef shared_map_state
#undef shared_map_state_record
#undef source_record
#undef map_row
#undef map_cell
#undef effect_record
#undef actor_record

#define QMAJIK_SEGMENT QMAJIK_SEGMENT_STATUS_EFFECTS
#include "actutil.c"
#undef QMAJIK_SEGMENT
#define create_protection_record make_record
#define link_protection_records insert_node_after
#define mark_protection_position blink_map_position
#include "protect.c"
#undef mark_protection_position
#undef link_protection_records
#undef create_protection_record

#include "linkfx.c"

#define allocated_words word_allocated_words
#define guarded_record effect_guarded_record
#define positioned_record effect_positioned_record
#define target_detail effect_target_detail
#define targeted_record effect_targeted_record
#define value_record effect_value_record
#define QMAJIK_SEGMENT QMAJIK_SEGMENT_STATUS_EFFECTS
#define QMAJIK_PART QMAJIK_PART_SECONDARY
#include "recops.c"
#undef QMAJIK_PART
#undef QMAJIK_SEGMENT
#undef value_record
#undef targeted_record
#undef target_detail
#undef positioned_record
#undef guarded_record
#undef allocated_words

#define actor_record drain_actor_record
#define map_cell drain_map_cell
#define map_row drain_map_row
#define shared_map_state_record drain_shared_map_state_record
#define source_effect drain_source_effect
#include "objdrain.c"
#undef shared_map_state
#undef source_effect
#undef shared_map_state_record
#undef map_row
#undef map_cell
#undef actor_record

#define create_effect_record make_record
#define link_effect_records insert_node_after
#include "poisonfx.c"
#undef link_effect_records
#undef create_effect_record

#include "poison.c"
#define start_actor_fleeing create_directional_fear_action
#include "fear.c"
#undef start_actor_fleeing
#undef shared_fear_state

/* ---- next historical module of the C21B30 translation unit ---- */
#undef QMAJIK_SEGMENT
#undef QMAJIK_PART

#include "gstate.h"
/* Contiguous default-frame modules at the end of C21B3. */

extern unsigned char video_class;

#include "relact.c"
#undef QMAJIK_PART
#undef QMAJIK_SEGMENT
#include "itemsucc.c"
#undef QMAJIK_PART
#undef QMAJIK_SEGMENT
#include "relfeat.c"
#undef QMAJIK_PART
#undef QMAJIK_SEGMENT
#include "phase.c"
