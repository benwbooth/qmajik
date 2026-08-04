#include "gstate.h"
/* Original item, effect, projectile, and line-movement translation unit. */

#define QMAJIK_ITEM_EFFECT_TRANSLATION_UNIT

extern unsigned char actor_detach_error;
extern unsigned char nd003a;
extern unsigned char display_mode;
extern unsigned char type_data_tail;
extern char far shared_message_buffer[];
#define message_buffer shared_message_buffer
#define QMAJIK_MESSAGE_BUFFER_DECLARED
#define QMAJIK_MESSAGE_BUFFER_DGROUP_OFFSET 20239U

extern int write_message_line();
extern int strcpy();
extern int strcat();
extern int sprintf();
extern int play_sound_effect();
extern void far *find_record_by_key_8();
extern int random_below();
extern long find_visible_actor();
extern char far *describe_related_owner();
extern int destroy_actor();
extern int select_record_mode();
extern int remove_actor_record();
extern int remove_actor_effect_chain();
extern int object_attempt_step();
extern int resolve_actor_attack();
extern int count_effect_amount();
extern int total_actor_effect();
extern int intercept_damage_with_shield();
extern int compute_actor_link_tier();
extern int actor_minimum_value();
extern void far *create_at_head_8();
extern void far *create_word_record();
extern int insert_node_after();
extern int create_event_record();
extern int rand();
extern int apply_poison();
extern int recycle_node_chain();
extern void far *create_class_object();
extern int find_open_position();
extern int place_cell_payload();
extern int clear_message_area();
extern int clear_screen_entries();
extern int add_text_list_entry();
extern void far *select_special_item();
extern void far *select_flagged_node();
extern int release_pooled_chain();
extern int attach_generation_record();
extern int walk_mutating_effects();
extern void far *find_record_by_key_14();
extern void far *create_generated_actor();
extern int place_map_object();
extern int path_reaches_coordinate();
extern int detach_and_free_object_run();
extern int mark_terrain_grid();
extern int position_is_in_view();
extern int moveto();
extern int draw_game_text();
extern int map_cell_glyph();
extern int apply_bounded_area();
extern int refresh_actor_view_edges();
extern char far *format_item_display_name();
extern int accumulate_record_value();
extern int update_active_record_value();
extern int visit_action_nodes();
extern int add_object_chain_to_cell();
extern int cell_accepts_object();
extern int dispatch_linked_effects();
extern int resolve_item_impact();
extern int putimage();
extern int detach_actor_from_cell();
extern int add_actor_to_cell();
extern int record_is_in_view();
extern int apply_position_damage();
extern int resolve_actor_collision();
extern int adjust_scrolling_view();
extern int apply_potion_effect();

#include "crftkind.h"

extern char message_move_where[];
#define craft_location_prompt (message_move_where + 5)
int craft_kind_types[QMAJIK_CRAFT_KIND_COUNT] =
    QMAJIK_CRAFT_KIND_INITIALIZER;
#define QMAJIK_CRAFT_KIND_TYPES_DEFINED

#define strike_message_buffer message_buffer
#define strike_message_suffix (strike_player_suffix + 9)
#define strike_observer_prefix (strike_observer_separator + 6)
#include "strkitem.c"
#undef strike_observer_prefix
#undef strike_message_suffix
#undef strike_message_buffer

#define apply_message_buffer message_buffer
#define apply_observer_prefix (strike_observer_separator + 6)
#include "applydef.c"
#undef apply_observer_prefix
#undef apply_message_buffer
#undef current_actor

#define actor_record timed_actor_record
#include "effecttm.c"
#undef actor_record

#define effect_message_buffer \
    ((char near *)QMAJIK_MESSAGE_BUFFER_DGROUP_OFFSET)
#define effect_no_longer no_longer_message
#include "effapply.c"
#undef effect_no_longer
#undef effect_message_buffer

#define actor_record attachment_actor_record
#define attach_record_to_actor apply_definition_effect
#include "actatt.c"
#undef attach_record_to_actor
#undef actor_record

#include "hazrevl.c"
#include "hazclear.c"
#include "splitrec.c"

#define level_text strike_message_prefix
#include "leveluse.c"
#undef level_text

#define positioned_record item_positioned_record
#define allocated_words item_allocated_words
#define target_detail item_target_detail
#define targeted_record item_targeted_record
#define value_record item_value_record
#define guarded_record item_guarded_record
#include "wr2f51.c"
#undef guarded_record
#undef value_record
#undef targeted_record
#undef target_detail
#undef allocated_words
#undef positioned_record

#define actor_record scan_actor_record
#define map_cell scan_map_cell
#define map_row scan_map_row
#define map_state_record scan_map_state_record
#include "cellscan.c"
#undef map_state
#undef map_state_record
#undef map_row
#undef map_cell
#undef actor_record

#include "fw2f51.c"

#define apply_combat_record apply_definition_effect
#include "combatfx.c"
#undef apply_combat_record
#undef current_actor

#include "mo2f51.c"

#define web_message_buffer message_buffer
#include "webtrap.c"
#undef web_message_buffer
#include "cellmake.c"

#define craft_message_buffer \
    ((char near *)QMAJIK_MESSAGE_BUFFER_DGROUP_OFFSET)
#include "itemcrft.c"
#undef craft_message_buffer
#include "effwalk.c"

#define cast_actor_prefix (strike_observer_separator + 6)
#define cast_actor_suffix (strike_observer_separator + 9)
#define cast_message_buffer message_buffer
#define cast_verb_suffix (inventory_status_format + 22)
#define cast_player_target (strike_player_suffix + 5)
#define cast_other_target (strike_observer_separator + 5)
#include "actcast.c"
#undef cast_other_target
#undef cast_player_target
#undef cast_verb_suffix
#undef cast_message_buffer
#undef cast_actor_suffix
#undef cast_actor_prefix

#define actor_record boost_actor_record
#define effect_record boost_effect_record
#define boost_suffix apply_observer_suffix
#include "actboost.c"
#undef boost_suffix
#undef effect_record
#undef actor_record

#define actor_record trigger_actor_record
#define map_cell trigger_map_cell
#define map_row trigger_map_row
#define display_cell trigger_display_cell
#define display_row trigger_display_row
#define shared_map_state_record trigger_shared_map_state_record
#include "celltrig.c"
#undef shared_map_state
#undef shared_map_state_record
#undef display_row
#undef display_cell
#undef map_row
#undef map_cell
#undef actor_record

#define map_cell mark_map_cell
#define display_cell mark_display_cell
#define map_state_record mark_map_state_record
#include "cellmark.c"
#undef map_state
#undef map_state_record
#undef display_cell
#undef map_cell

#include "efadd.c"
#include "wandfx.c"
#include "projfly.c"

#define finish_special_line_actor scan_actor_cell_objects
#include "linemove.c"
#undef finish_special_line_actor

#include "efcons.c"

#define transfer_owner_missing craft_no_owner_message
#define transfer_item_prompt craft_item_prompt
#define transfer_target_source_missing craft_no_source_message
#define transfer_no_owner craft_null_message
#include "itemxfer.c"
#undef transfer_no_owner
#undef transfer_target_source_missing
#undef transfer_item_prompt
#undef transfer_owner_missing
extern int add_text_list_entry(void far *object, char far *suffix);
#include "dropitem.c"

#define potion_message_buffer message_buffer
#define potion_is_text apply_observer_suffix
#define potion_the_text boost_prefix
#include "potion.c"
#undef potion_the_text
#undef potion_is_text
#undef potion_message_buffer

#define map_cell spawn_map_cell
#define map_row spawn_map_row
#define shared_map_state_record spawn_shared_map_state_record
#include "spawnone.c"
#undef shared_map_state
#undef shared_map_state_record
#undef map_row
#undef map_cell

#include "mismode.c"

#define value_record leaf_value_record
#define map_cell leaf_map_cell
#define map_row leaf_map_row
#define flag_record leaf_flag_record
#define pointer_flags leaf_pointer_flags
#include "lv2f51.c"
#undef pointer_flags
#undef flag_record
#undef map_row
#undef map_cell
#undef value_record

#define actor_record fog_actor_record
#define shared_actor_state_record fog_shared_actor_state_record
#include "fogwarn.c"
#undef shared_actor_state_record
#undef actor_record
