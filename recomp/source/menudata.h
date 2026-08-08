#ifndef QMAJIK_MENU_DISPLAY_DATA_H
#define QMAJIK_MENU_DISPLAY_DATA_H

#include "menus.h"

enum qmajik_menu_data_capacity {
    QMAJIK_HANDSLOT_ROUTE_CAPACITY = 14
};

typedef struct qmajik_handslot_route {
    int slot;
    int fallback;
} qmajik_handslot_route;

/* Canonical semantic layout for menu state, equipment metadata, menu
   entries, keyboard labels, and the screen cells hidden by a menu. */
typedef struct menu_display_data_layout menu_display_data_layout;
extern menu_display_data_layout menu_display_data;

extern char menu_drop_put_prefix[];
extern char menu_pack_article[];
extern char menu_text_you_put_the[];
extern char menu_text_goes_in_the_pack[];
extern char menu_text_nothing_chosen[];
extern char menu_text_hey_no_horsing_4789[];
extern char menu_text_right_hand[];
extern char menu_text_right_hand_2[];
extern char menu_text_left_hand[];
extern char menu_text_shield_arm[];
extern char menu_text_shield_arm_2[];
extern char menu_text_belt[];
extern char menu_text_belt_2[];
extern char menu_text_head[];
extern char menu_text_neck[];
extern char menu_text_neck_2[];
extern char menu_text_hands[];
extern char menu_text_hands_2[];
extern char menu_text_feet[];
extern char menu_text_right_wrist[];
extern char menu_text_left_wrist[];
extern char menu_text_right_ring_finger[];
extern char menu_text_right_ring_finger_2[];
extern char menu_text_right_index_finger[];
extern char menu_text_left_ring_finger[];
extern char menu_text_left_index_finger[];
extern char menu_text_armor[];
extern char menu_text_cloak[];
extern char menu_text_a[];
extern char menu_text_b[];
extern char menu_text_c[];
extern char menu_text_f[];
extern char menu_text_g[];
extern char menu_text_h[];
extern char menu_text_i[];
extern char menu_text_j[];
extern char menu_text_l[];
extern char menu_text_n[];
extern char menu_text_o[];
extern char menu_text_p[];
extern char menu_text_q[];
extern char menu_text_u[];
extern char menu_text_v[];
extern char menu_text_w[];
extern char menu_text_x[];
extern char menu_text_y[];
extern char menu_text_z[];
extern char menu_text_a_2[];
extern char menu_text_b_2[];
extern char menu_text_c_2[];
extern char menu_text_d[];
extern char menu_text_e[];
extern char menu_text_f_2[];
extern char menu_text_g_2[];
extern char menu_text_h_2[];
extern char menu_text_i_2[];
extern char menu_text_j_2[];
extern char menu_text_k[];
extern char menu_text_l_2[];
extern char menu_text_m[];
extern char menu_text_n_2[];
extern char menu_text_o_2[];
extern char menu_text_p_2[];
extern char menu_text_q_2[];
extern char menu_text_r[];
extern char menu_text_s[];
extern char menu_text_t[];
extern char menu_text_u_2[];
extern char menu_text_v_2[];
extern char menu_text_w_2[];
extern char menu_text_x_2[];
extern char menu_text_y_2[];
extern char menu_text_z_2[];
extern char menu_empty_text[];
extern char menu_colon_text[];
extern char menu_list_open_text[];
extern char menu_list_prompt_text[];
extern char menu_list_separator_text[];
extern char menu_list_close_text[];
extern char menu_list_entry_format[];
extern char menu_list_more_text[];
extern char menu_list_page_close_text[];
extern char menu_selection_close[];
extern char menu_selection_detail_format[];
extern char menu_collapse_focus_message[];
extern char menu_collapse_seen_message[];
extern char menu_push_wall_focus_message[];
extern char menu_push_wall_seen_message[];
extern char menu_dangling_message[];
extern char menu_interrupted_message[];
extern char menu_dig_attempt_message[];
extern char menu_dig_success_message[];
extern char menu_dig_tired_message[];
extern char menu_throw_aborted[];
extern char menu_drop_twitch[];
extern char menu_throw_succeeded[];
extern char menu_throw_nothing[];
extern char menu_read_no_hands[];
extern char menu_no_item_notificatio_5537[];
extern char menu_item_notification_message[];
extern char menu_hand_prompt[];
extern char menu_zap_confused[];
extern char menu_zap_no_charges[];
extern char menu_zap_empty[];
extern char menu_read_blind[];
extern char menu_read_too_dark[];
extern char menu_read_flying[];
extern char menu_read_prefix[];
extern char menu_read_disintegrates[];
extern char menu_read_nothing[];
extern char menu_handslot_prompt[];
extern char menu_wear_no_pack[];
extern char menu_wear_while_flying[];
extern char menu_wear_nothing_to_fast[];
extern char menu_wear_too_many_pins[];
extern char menu_wear_remove_first[];
extern char menu_wear_prefix[];
extern char menu_takeoff_prompt[];
extern char menu_takeoff_hands_first[];
extern char menu_takeoff_prefix[];
extern char menu_action_i_empty_pack[];
extern char menu_action_i_pack_prompt[];
extern char menu_pack_no_hands[];
extern char menu_drop_remove_first[];
extern char menu_drop_remove_suffix[];
extern char menu_inventory_overflow__6126[];
extern char menu_text_in_pack[];
extern char menu_drop_no_hands[];
extern char menu_drop_nothing[];
extern char menu_drop_amount_prompt[];
extern char menu_drop_container_prefix[];
extern char menu_drop_container_join[];
extern char menu_drop_container_suffix[];
extern char menu_drop_prefix[];
extern char menu_nested_inventory_position[];
extern char menu_action_e_not_wearing[];
extern char menu_action_e_equipment[];
extern char menu_action_e_no_limbs[];

struct menu_display_data_layout {
    char outcome_suffix[8];
    char far *put_message_prefix;
    char far *pack_message_suffix;
    char far *nothing_selected_message;
    char far *action_blocked_message;
    int object_selection_state;
    int equipment_slot_enabled[QMAJIK_EQUIPMENT_SLOT_COUNT];
    qmajik_handslot_route equipment_slot_routes[
        QMAJIK_HANDSLOT_ROUTE_CAPACITY];
    char far *equipment_slot_captions[QMAJIK_EQUIPMENT_SLOT_COUNT];
    qmajik_menu_entry entries[QMAJIK_MENU_WORK_ENTRY_CAPACITY];
    char far *label_templates[QMAJIK_MENU_BUFFER_CAPACITY];
    int next_label;
    int entry_count;
    int saved_screen_cells[QMAJIK_SCREEN_CELL_COLUMNS]
                          [QMAJIK_SCREEN_CELL_ROWS];
};

#endif
