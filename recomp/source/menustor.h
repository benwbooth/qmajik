/* Private initialized storage for menuall.c.  The field order is the
   original Turbo C data order, but every region now has its actual type. */
/* ===== Begin inlined source: MENUDATA.C ===== */
#include "menudata.h"

menu_display_data_layout menu_display_data = {
    "there!",
    menu_drop_put_prefix,
    menu_text_goes_in_the_pack,
    menu_text_nothing_chosen,
    menu_text_hey_no_horsing_4789,
    0,
    {
        0, 0, 0, 1,
        1, 0, 0, 0,
        0, 0, 0, 0,
        0, 0, 1, 1
    },
    {
        {10, 10},
        {14, 0},
        {15, 0},
        {4, 0},
        {5, 0},
        {6, 0},
        {7, 0},
        {8, 13},
        {2, 0},
        {3, 0},
        {11, 11},
        {12, 12},
        {13, 0},
        {9, 0}
    },
    {
        menu_text_right_hand,
        menu_text_left_hand,
        menu_text_shield_arm,
        menu_text_belt,
        menu_text_head,
        menu_text_neck,
        menu_text_hands,
        menu_text_feet,
        menu_text_right_wrist,
        menu_text_left_wrist,
        menu_text_right_ring_finger,
        menu_text_right_index_finger,
        menu_text_left_ring_finger,
        menu_text_left_index_finger,
        menu_text_armor,
        menu_text_cloak
    },
    {{0}},
    {
        menu_text_a,
        menu_text_b,
        menu_text_c,
        menu_text_right_hand_2,
        menu_text_you_put_the,
        menu_text_f,
        menu_text_g,
        menu_text_h,
        menu_text_i,
        menu_text_j,
        menu_text_neck_2,
        menu_text_l,
        menu_text_shield_arm_2,
        menu_text_n,
        menu_text_o,
        menu_text_p,
        menu_text_q,
        menu_text_right_ring_finger_2,
        menu_text_hands_2,
        menu_text_belt_2,
        menu_text_u,
        menu_text_v,
        menu_text_w,
        menu_text_x,
        menu_text_y,
        menu_text_z,
        menu_text_a_2,
        menu_text_b_2,
        menu_text_c_2,
        menu_text_d,
        menu_text_e,
        menu_text_f_2,
        menu_text_g_2,
        menu_text_h_2,
        menu_text_i_2,
        menu_text_j_2,
        menu_text_k,
        menu_text_l_2,
        menu_text_m,
        menu_text_n_2,
        menu_text_o_2,
        menu_text_p_2,
        menu_text_q_2,
        menu_text_r,
        menu_text_s,
        menu_text_t,
        menu_text_u_2,
        menu_text_v_2,
        menu_text_w_2,
        menu_text_x_2,
        menu_text_y_2,
        menu_text_z_2
    },
    0,
    0,
    {{0}}
};

/* Some strings intentionally occupy adjacent objects: pointers into the
   original data selected useful suffixes such as "d", "e", and "s". */
char menu_drop_put_prefix[sizeof("You put ") - 1] = "You put ";
char menu_pack_article[sizeof("th") - 1] = "th";
char menu_text_you_put_the[] = "e";
char menu_text_goes_in_the_pack[] = " goes in the pack.";
char menu_text_nothing_chosen[] = "Nothing chosen.";
char menu_text_hey_no_horsing_4789[] = "Hey! NO horsing around near my shop!";
char menu_text_right_hand[sizeof("right han") - 1] = "right han";
char menu_text_right_hand_2[] = "d";
char menu_text_left_hand[] = "left hand";
char menu_text_shield_arm[sizeof("shield ar") - 1] = "shield ar";
char menu_text_shield_arm_2[] = "m";
char menu_text_belt[sizeof("bel") - 1] = "bel";
char menu_text_belt_2[] = "t";
char menu_text_head[] = "head";
char menu_text_neck[sizeof("nec") - 1] = "nec";
char menu_text_neck_2[] = "k";
char menu_text_hands[sizeof("hand") - 1] = "hand";
char menu_text_hands_2[] = "s";
char menu_text_feet[] = "feet";
char menu_text_right_wrist[] = "right wrist";
char menu_text_left_wrist[] = "left wrist";
char menu_text_right_ring_finger[sizeof("right ring finge") - 1] = "right ring finge";
char menu_text_right_ring_finger_2[] = "r";
char menu_text_right_index_finger[] = "right index finger";
char menu_text_left_ring_finger[] = "left ring finger";
char menu_text_left_index_finger[] = "left index finger";
char menu_text_armor[] = "armor";
char menu_text_cloak[] = "cloak";
char menu_text_a[] = "a";
char menu_text_b[] = "b";
char menu_text_c[] = "c";
char menu_text_f[] = "f";
char menu_text_g[] = "g";
char menu_text_h[] = "h";
char menu_text_i[] = "i";
char menu_text_j[] = "j";
char menu_text_l[] = "l";
char menu_text_n[] = "n";
char menu_text_o[] = "o";
char menu_text_p[] = "p";
char menu_text_q[] = "q";
char menu_text_u[] = "u";
char menu_text_v[] = "v";
char menu_text_w[] = "w";
char menu_text_x[] = "x";
char menu_text_y[] = "y";
char menu_text_z[] = "z";
char menu_text_a_2[] = "A";
char menu_text_b_2[] = "B";
char menu_text_c_2[] = "C";
char menu_text_d[] = "D";
char menu_text_e[] = "E";
char menu_text_f_2[] = "F";
char menu_text_g_2[] = "G";
char menu_text_h_2[] = "H";
char menu_text_i_2[] = "I";
char menu_text_j_2[] = "J";
char menu_text_k[] = "K";
char menu_text_l_2[] = "L";
char menu_text_m[] = "M";
char menu_text_n_2[] = "N";
char menu_text_o_2[] = "O";
char menu_text_p_2[] = "P";
char menu_text_q_2[] = "Q";
char menu_text_r[] = "R";
char menu_text_s[] = "S";
char menu_text_t[] = "T";
char menu_text_u_2[] = "U";
char menu_text_v_2[] = "V";
char menu_text_w_2[] = "W";
char menu_text_x_2[] = "X";
char menu_text_y_2[] = "Y";
char menu_text_z_2[] = "Z";
char menu_empty_text[] = " ";
char menu_colon_text[] = ":";
char menu_list_open_text[sizeof(" ") - 1] = " ";
char menu_list_prompt_text[] = "[";
char menu_list_separator_text[] = " - ";
char menu_list_close_text[] = " ? esc] ";
char menu_list_entry_format[] = "%s";
char menu_list_more_text[] = ", <SPACE> next pg, - prev pg,";
char menu_list_page_close_text[] = " <ESC>]";
char menu_selection_close[] = " ? esc]";
char menu_selection_detail_format[] = "%s (%d)";
char menu_collapse_focus_message[] = "you collapse under the load!";
char menu_collapse_seen_message[] = "it collapses under the load!";
char menu_push_wall_focus_message[] = "you push yourself off the wall";
char menu_push_wall_seen_message[] = "it pushes itself off the wall";
char menu_dangling_message[] = "you can't walk with your feet dangling in the air";
char menu_interrupted_message[] = "the spellcast was interrupted";
char menu_dig_attempt_message[] = "you start digging through the wall";
char menu_dig_success_message[] = "you dig through the wall";
char menu_dig_tired_message[] = "digging is a tiring task, don't you think?";
char menu_throw_aborted[] = "throw aborted";
char menu_drop_twitch[] = "your hands twitch";
char menu_throw_succeeded[] = "nice toss";
char menu_throw_nothing[] = "Nothing thrown.";
char menu_read_no_hands[] = "You have no hands!";
char menu_no_item_notificatio_5537[] = "No applicable objects";
char menu_item_notification_message[] = "Which one: ";
char menu_hand_prompt[] = "In hand: ";
char menu_zap_confused[] = "too confused to zap!";
char menu_zap_no_charges[] = "No charges on this puppy!";
char menu_zap_empty[] = "Zero charges left!";
char menu_read_blind[] = "You are blind!";
char menu_read_too_dark[] = "too dark to read scrolls!";
char menu_read_flying[] = "cannot read while flying!";
char menu_read_prefix[] = "You read the";
char menu_read_disintegrates[] = "it disintegrates after being read!";
char menu_read_nothing[] = "Nothing read";
char menu_handslot_prompt[] = "Fasten it to what? ";
char menu_wear_no_pack[] = "nothing in your pack!";
char menu_wear_while_flying[] = "cannot wear things while flying!";
char menu_wear_nothing_to_fast[] = "nothing to fasten it to!";
char menu_wear_too_many_pins[] = "no room for more pins!";
char menu_wear_remove_first[] = "remove the one you are wearing first!";
char menu_wear_prefix[] = "You put on the";
char menu_takeoff_prompt[] = "Take off what?";
char menu_takeoff_hands_first[] = "(P)ut things in your hand in the pack";
char menu_takeoff_prefix[] = "You take off the";
char menu_action_i_empty_pack[] = "nothing in your pack";
char menu_action_i_pack_prompt[] = "Pack: ";
char menu_pack_no_hands[] = "having no hands, you can't put items in a pack!";
char menu_drop_remove_first[] = "You must take off the";
char menu_drop_remove_suffix[] = " first";
char menu_inventory_overflow__6126[] = "your pack is full, it falls to the ground";
char menu_text_in_pack[] = "In pack";
char menu_drop_no_hands[] = "You cannot drop anything, having no hands!";
char menu_drop_nothing[] = "nothing dropped";
char menu_drop_amount_prompt[] = "How many? [0 - %d] ";
char menu_drop_container_prefix[sizeof("put it") - 1] = "put it";
char menu_drop_container_join[] = " in the";
char menu_drop_container_suffix[] = " (y/n/<ESC>)? ";
char menu_drop_prefix[] = "you dropped";
char menu_nested_inventory_position[] = " pin";
char menu_action_e_not_wearing[] = "not wearing anything";
char menu_action_e_equipment[] = "Equipment:";
char menu_action_e_no_limbs[] = "You have no limbs!";
/* ===== End inlined source: MENUDATA.C ===== */
