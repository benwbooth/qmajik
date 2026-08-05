#include "qapi.h"
#include "qconst.h"
#include "gstate.h"
#include "legacyio.h"
/* Original item, effect, projectile, and line-movement translation unit. */

#define QMAJIK_ITEM_EFFECT_TRANSLATION_UNIT

extern unsigned char floor_list_table;
extern unsigned char item_definition_data;
extern unsigned char video_class;
extern unsigned char master_variant_table_end;
extern char far shared_message_buffer[];
#define message_buffer shared_message_buffer
#define QMAJIK_MESSAGE_BUFFER_DECLARED
#define QMAJIK_MESSAGE_BUFFER_DGROUP_OFFSET 20239U

#ifndef __clang__
extern int write_message_line();
#endif
#ifndef __clang__
extern int strcpy();
#endif
#ifndef __clang__
extern int strcat();
#endif
#ifndef __clang__
extern int play_sound_effect();
#endif
#ifndef __clang__
extern void far *find_record_by_kind();
#endif
#ifndef __clang__
extern int random_below();
#endif
#ifndef __clang__
extern long find_visible_actor();
#endif
#ifndef __clang__
extern char far *describe_related_owner();
#endif
#ifndef __clang__
extern int destroy_actor();
#endif
#ifndef __clang__
extern int set_record_state();
#endif
#ifndef __clang__
extern int remove_actor_record();
#endif
#ifndef __clang__
extern int detach_and_free_effect();
#endif
#ifndef __clang__
extern int object_attempt_step();
#endif
#ifndef __clang__
extern int resolve_actor_attack();
#endif
#ifndef __clang__
extern int count_effect_amount();
#endif
#ifndef __clang__
extern int total_actor_effect();
#endif
#ifndef __clang__
extern int intercept_damage_with_shield();
#endif
#ifndef __clang__
extern int attack_speed_tier();
#endif
#ifndef __clang__
extern int pace_after_effects();
#endif
#ifndef __clang__
extern void far *prepend_effect_record();
#endif
#ifndef __clang__
extern void far *make_record();
#endif
#ifndef __clang__
extern int insert_node_after();
#endif
#ifndef __clang__
extern int create_event_record();
#endif
#ifndef __clang__
extern int rand();
#endif
#ifndef __clang__
extern int apply_poison();
#endif
#ifndef __clang__
extern int free_record_chain();
#endif
#ifndef __clang__
extern void far *create_creature();
#endif
#ifndef __clang__
extern int find_open_position();
#endif
#ifndef __clang__
extern int place_cell_payload();
#endif
#ifndef __clang__
extern int clear_message_area();
#endif
#ifndef __clang__
extern int clear_screen_entries();
#endif
#ifndef __clang__
extern int add_text_list_entry();
#endif
#ifndef __clang__
extern void far *list_pack_spellbooks();
#endif
#ifndef __clang__
extern void far *list_spellbook_pages();
#endif
#ifndef __clang__
extern int release_item_chain();
#endif
#ifndef __clang__
extern int attach_generation_record();
#endif
#ifndef __clang__
extern int walk_mutating_effects();
#endif
#ifndef __clang__
extern void far *find_record_by_tag();
#endif
#ifndef __clang__
extern void far *manufacture_item();
#endif
#ifndef __clang__
extern int place_on_map();
#endif
#ifndef __clang__
extern int can_see_coordinate();
#endif
#ifndef __clang__
extern int detach_and_free_object_run();
#endif
#ifndef __clang__
extern int mark_terrain_grid();
#endif
#ifndef __clang__
extern int position_is_in_view();
#endif
#ifndef __clang__
extern int moveto();
#endif
#ifndef __clang__
extern int draw_game_text();
#endif
#ifndef __clang__
extern int map_cell_glyph();
#endif
#ifndef __clang__
extern int apply_bounded_area();
#endif
#ifndef __clang__
extern int refresh_actor_view_edges();
#endif
#ifndef __clang__
extern char far *format_item_display_name();
#endif
#ifndef __clang__
extern int accumulate_record_value();
#endif
#ifndef __clang__
extern int update_active_record_value();
#endif
#ifndef __clang__
extern int any_effect_handles();
#endif
#ifndef __clang__
extern int add_object_chain_to_cell();
#endif
#ifndef __clang__
extern int cell_accepts_object();
#endif
#ifndef __clang__
extern int run_to_hit_handlers();
#endif
#ifndef __clang__
extern int resolve_item_impact();
#endif
#ifndef __clang__
extern int putimage();
#endif
#ifndef __clang__
extern int detach_actor_from_cell();
#endif
#ifndef __clang__
extern int add_actor_to_cell();
#endif
#ifndef __clang__
extern int record_is_in_view();
#endif
#ifndef __clang__
extern int apply_position_damage();
#endif
#ifndef __clang__
extern int resolve_actor_collision();
#endif
#ifndef __clang__
extern int adjust_scrolling_view();
#endif
#ifndef __clang__
extern int apply_potion_effect();
#endif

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
#undef hero

#include "effecttm.c"

#define effect_message_buffer \
    ((char near *)QMAJIK_MESSAGE_BUFFER_DGROUP_OFFSET)
#define effect_no_longer no_longer_message
#include "effapply.c"
#undef effect_no_longer
#undef effect_message_buffer

#define attach_record_to_actor apply_definition_effect
#include "actatt.c"
#undef attach_record_to_actor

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
#include "itemfail.c"
#undef guarded_record
#undef value_record
#undef targeted_record
#undef target_detail
#undef allocated_words
#undef positioned_record

#include "cellscan.c"

#include "pitturn.c"

#define apply_combat_record apply_definition_effect
#include "combatfx.c"
#undef apply_combat_record
#undef hero

#include "webturn.c"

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

#define boost_suffix apply_observer_suffix
#include "actboost.c"
#undef boost_suffix

#include "celltrig.c"

#include "cellmark.c"

#include "manachrg.c"
#include "wandfx.c"
#include "projfly.c"

#define finish_special_line_actor scan_actor_cell_objects
#include "linemove.c"
#undef finish_special_line_actor

#include "aurafade.c"

#define transfer_owner_missing craft_no_owner_message
#define transfer_item_prompt craft_item_prompt
#define transfer_target_source_missing craft_no_source_message
#define transfer_no_owner craft_null_message
#include "itemxfer.c"
#undef transfer_no_owner
#undef transfer_target_source_missing
#undef transfer_item_prompt
#undef transfer_owner_missing
#ifndef __clang__
extern int add_text_list_entry(void far *object, char far *suffix);
#endif
#include "dropitem.c"

#define potion_message_buffer message_buffer
#define potion_is_text apply_observer_suffix
#define potion_the_text boost_prefix
#include "potion.c"
#undef potion_the_text
#undef potion_is_text
#undef potion_message_buffer

#include "spawnone.c"

#include "mismode.c"

#include "modeclr.c"

#include "fogwarn.c"
