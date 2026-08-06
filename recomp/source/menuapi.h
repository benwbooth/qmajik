#ifndef QMAJIK_MENUAPI_H
#define QMAJIK_MENUAPI_H

#include "apitypes.h"

/* Canonical C89 declarations for menus, inventory, and equipment. */
int actor_weight();
int add_text_list_entry(void far *object, char far *suffix);
int append_flagged_node();
int apply_record_at_encoded_position QMAJIK_CALL_PARAMS(( void far *record, qmajik_effect_record far *target_effect));
int clear_screen_entries();
int clear_screen_rows QMAJIK_CALL_PARAMS((int rows));
int copy_visible_terrain QMAJIK_CALL_PARAMS((int width));
int draw_actor_inventory();
int drop_item QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int find_free_equipment_slot();
int insert_inventory_chain();
int items_do_not_stack QMAJIK_CALL_PARAMS((qmajik_item far *candidate, qmajik_item far *existing));
int list_equipment QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int list_pack QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int move_actor_direction();
int object_attempt_step();
int read_scroll QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int redraw_screen_rows QMAJIK_CALL_PARAMS((int rows));
int resolve_record_position();
int select_pin_anchor_slot();
int stow_held_item QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int take_off_item QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int throw_item QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int unlink_actor_node();
int unlink_and_recycle_record(qmajik_pool_record far *record);
int unlink_fastened_item_run QMAJIK_CALL_PARAMS((qmajik_item far *first_item));
int unlink_headed_node();
int unlink_node();
int wear_item QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int zap_held_wand QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
qmajik_pool_record far *select_ability_from_menu( char far *prompt, int show_details);
void far * clone_object_record();
void far * notify_matching_items();
void far * select_held_item_by_category();
void far *select_filtered_pack_item QMAJIK_CALL_PARAMS((qmajik_actor far *owner, register int category_filter));
void far *select_menu_list_record(char far *prompt, int open_full_page_immediately);

#endif
