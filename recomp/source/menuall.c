#define QMAJIK_TURBO_CALL_HEADER "mnucall.h"
#include "qapi.h"
#include "qconst.h"
#include "records.h"
/* Original screen-menu, inventory, and equipment-action translation unit. */

/* ===== Begin inlined source: MENUDATA.C ===== */
/* Relocation-aware menu and display data recovered from MAJIK.EXE. */
/* This is serialized data, so byte-image literals stay hexadecimal;
   pointer slots remain real linker fixups and carry stable ordinals. */
#include "menudata.h"
menu_display_data_layout menu_display_data = {
    {
        0x74, 0x68, 0x65, 0x72, 0x65, 0x21, 0x00, 0x00,
    },
    (void far *)menu_drop_put_prefix,
    (void far *)menu_text_goes_in_the_pack,
    (void far *)menu_text_nothing_chosen,
    (void far *)menu_text_hey_no_horsing_4789,
    {
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00,
        0x01, 0x00, 0x0a, 0x00, 0x0a, 0x00, 0x0e, 0x00, 0x00, 0x00, 0x0f, 0x00, 0x00, 0x00, 0x04, 0x00,
        0x00, 0x00, 0x05, 0x00, 0x00, 0x00, 0x06, 0x00, 0x00, 0x00, 0x07, 0x00, 0x00, 0x00, 0x08, 0x00,
        0x0d, 0x00, 0x02, 0x00, 0x00, 0x00, 0x03, 0x00, 0x00, 0x00, 0x0b, 0x00, 0x0b, 0x00, 0x0c, 0x00,
        0x0c, 0x00, 0x0d, 0x00, 0x00, 0x00, 0x09, 0x00, 0x00, 0x00,
    },
    (void far *)menu_text_right_hand,
    (void far *)menu_text_left_hand,
    (void far *)menu_text_shield_arm,
    (void far *)menu_text_belt,
    (void far *)menu_text_head,
    (void far *)menu_text_neck,
    (void far *)menu_text_hands,
    (void far *)menu_text_feet,
    (void far *)menu_text_right_wrist,
    (void far *)menu_text_left_wrist,
    (void far *)menu_text_right_ring_finger,
    (void far *)menu_text_right_index_finger,
    (void far *)menu_text_left_ring_finger,
    (void far *)menu_text_left_index_finger,
    (void far *)menu_text_armor,
    (void far *)menu_text_cloak,
    {
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    },
    (void far *)menu_text_a,
    (void far *)menu_text_b,
    (void far *)menu_text_c,
    (void far *)menu_text_right_hand_2,
    (void far *)menu_text_you_put_the,
    (void far *)menu_text_f,
    (void far *)menu_text_g,
    (void far *)menu_text_h,
    (void far *)menu_text_i,
    (void far *)menu_text_j,
    (void far *)menu_text_neck_2,
    (void far *)menu_text_l,
    (void far *)menu_text_shield_arm_2,
    (void far *)menu_text_n,
    (void far *)menu_text_o,
    (void far *)menu_text_p,
    (void far *)menu_text_q,
    (void far *)menu_text_right_ring_finger_2,
    (void far *)menu_text_hands_2,
    (void far *)menu_text_belt_2,
    (void far *)menu_text_u,
    (void far *)menu_text_v,
    (void far *)menu_text_w,
    (void far *)menu_text_x,
    (void far *)menu_text_y,
    (void far *)menu_text_z,
    (void far *)menu_text_a_2,
    (void far *)menu_text_b_2,
    (void far *)menu_text_c_2,
    (void far *)menu_text_d,
    (void far *)menu_text_e,
    (void far *)menu_text_f_2,
    (void far *)menu_text_g_2,
    (void far *)menu_text_h_2,
    (void far *)menu_text_i_2,
    (void far *)menu_text_j_2,
    (void far *)menu_text_k,
    (void far *)menu_text_l_2,
    (void far *)menu_text_m,
    (void far *)menu_text_n_2,
    (void far *)menu_text_o_2,
    (void far *)menu_text_p_2,
    (void far *)menu_text_q_2,
    (void far *)menu_text_r,
    (void far *)menu_text_s,
    (void far *)menu_text_t,
    (void far *)menu_text_u_2,
    (void far *)menu_text_v_2,
    (void far *)menu_text_w_2,
    (void far *)menu_text_x_2,
    (void far *)menu_text_y_2,
    (void far *)menu_text_z_2,
    {
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
    },
};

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

/* Linked-record cleanup recovered from MAJIK.EXE. */


/* Unlink a record from its list, recycle everything hanging beneath it,
   then release the record itself to the pool. */
int unlink_and_recycle_record(qmajik_pool_record far *record)
{
    if (record->previous != 0)
        record->previous->next = record->next;
    if (record->next != 0)
        record->next->previous = record->previous;
    free_record_chain(record->contents);
    release_item_chain(record);
    return 0;
}


#define QMAJIK_PART QMAJIK_PART_PRIMARY
/* ===== Begin inlined source: screenui.c ===== */
#include "qapi.h"
#include "gstate.h"
#include "menus.h"
#include "menudata.h"
/* Screen/table initialization routines recovered from MAJIK.EXE. */

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_PRIMARY
#define screen_entries \
    (*(qmajik_menu_entry near (*)[QMAJIK_MENU_SCREEN_CAPACITY]) \
         ((unsigned char near *)&menu_display_data + \
          QMAJIK_MENU_ENTRY_DATA_OFFSET))
#define screen_table_state \
    (*(int near *)((unsigned char near *)&menu_display_data + \
                   QMAJIK_MENU_LABEL_COUNTER_OFFSET))
#define screen_entry_count \
    QMAJIK_MENU_LIST_COUNT_NEAR(menu_display_data)

/* Empty the menu-slot table: blank each filled entry's text, drop its
   record, and reset both counters (the next-label counter at menu_display_data+3778
   and the filled-slot count at +3780). */
int clear_screen_entries(void)
{
    register int index;

    for (index = 0; index < screen_entry_count; ++index) {
        screen_entries[index].target.storage = 0L;
        strcpy(screen_entries[index].text, menu_empty_text);
    }
    screen_table_state = 0;
    screen_entry_count = 0;
    return 0;
}

#undef menu_empty_text
#undef screen_entry_count
#undef screen_table_state
#undef screen_entries
#endif


#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_SECONDARY
enum screen_clear_rule {
    SCREEN_CLEAR_CGA_COLOUR_CLASS = 2,
    SCREEN_CLEAR_CGA_GRAPHICS_MODE = 4,
    SCREEN_CLEAR_FIRST_ROW = 1,
    SCREEN_CLEAR_COLUMNS = 24,
    SCREEN_CLEAR_COPY_OPERATION = 0
};

extern unsigned char video_class;
#define screen_display \
    (*(qmajik_display_runtime far *) \
         ((unsigned char far *)&video_class - \
          QMAJIK_DISPLAY_SETUP_PREFIX_BYTES))

/* Blank the screen rows a menu page will use: video class 2 resets the
   mode and redraws the border; otherwise the wipe image blanks each of
   the 24 cells across every requested row. */
int clear_screen_rows(int rows)
{
    register int row;
    register int column;

    if (screen_display.video_class == SCREEN_CLEAR_CGA_COLOUR_CLASS) {
        setgraphmode(SCREEN_CLEAR_CGA_GRAPHICS_MODE);
        draw_layered_viewport_border();
    } else {
        for (row = SCREEN_CLEAR_FIRST_ROW;
             row < rows + SCREEN_CLEAR_FIRST_ROW; ++row)
            for (column = 0; column < SCREEN_CLEAR_COLUMNS; ++column)
                putimage((column + 1) * screen_display.cell_width,
                         screen_display.cell_height * row,
                         shared_game_state.view_wipe_image,
                         SCREEN_CLEAR_COPY_OPERATION);
    }
    return 0;
}

#undef screen_display
#endif


#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_TERTIARY
/* Run the five per-draw stages in order over one context. */
int refresh_creature_panel(void far *context)
{
    process_stage_one(context);
    process_stage_two(context);
    process_stage_three(context);
    process_stage_four(context);
    process_stage_five(context);
    return 0;
}
#endif
/* ===== End inlined source: screenui.c ===== */
#undef QMAJIK_PART

/* ===== Begin inlined source: listtext.c ===== */
#include "qapi.h"
#include "menus.h"
#include "menudata.h"
/* Text-list entry construction recovered from MAJIK.EXE. */

/* View of the caption/names block at 0x4_A140 (menu_display_data; catalog 7): the
   menu slots start at +0xb2, the per-slot label templates at +0xdf2,
   and the two counters behind them track the next label and the number
   of filled slots. */
struct text_list_state {
    unsigned char captions_head[QMAJIK_MENU_ENTRY_DATA_OFFSET];
                                        /* opening strings, message pointers,
                                           pin-slot table, routes, slot captions */
    qmajik_menu_entry entries[QMAJIK_MENU_BUFFER_CAPACITY];
                                        /* +178: the menu slots */
    qmajik_menu_entry unaddressed_entry; /* a 53rd slot, never filled here */
    char far *label_templates[QMAJIK_MENU_BUFFER_CAPACITY];
    int next_label;                     /* +0xec2: labels handed out so far */
    int entry_count;                    /* +0xec4: menu slots filled */
};

#define text_list_state \
    (*(struct text_list_state near *)((unsigned char near *)&menu_display_data))



/* Append one menu entry: take the next label template, add a colon, the
   optional suffix (a slot caption) and another colon, and remember the
   record the entry stands for. Entries past slot 51 are dropped. */
int add_text_list_entry(void far *object, char far *suffix)
{
    if (text_list_state.entry_count <= QMAJIK_MENU_BUFFER_LAST_INDEX) {
        text_list_state.entries[text_list_state.entry_count].target.record =
            object;
        strcpy(
            text_list_state.entries[text_list_state.entry_count].text,
            text_list_state.label_templates[text_list_state.next_label++]);
        strcat(
            text_list_state.entries[text_list_state.entry_count].text,
            menu_colon_text);
        if (suffix != 0) {
            strcat(
                text_list_state.entries[text_list_state.entry_count].text,
                suffix);
            strcat(
                text_list_state.entries[text_list_state.entry_count].text,
                menu_colon_text);
        }
        ++text_list_state.entry_count;
    }
    return 0;
}
/* ===== End inlined source: listtext.c ===== */

#define QMAJIK_PART QMAJIK_PART_SECONDARY
/* ===== Begin inlined source: screenui.c ===== */
#include "qapi.h"
#include "gstate.h"
#include "menus.h"
#include "menudata.h"
/* Screen/table initialization routines recovered from MAJIK.EXE. */

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_PRIMARY
#define screen_entries \
    (*(qmajik_menu_entry near (*)[QMAJIK_MENU_SCREEN_CAPACITY]) \
         ((unsigned char near *)&menu_display_data + \
          QMAJIK_MENU_ENTRY_DATA_OFFSET))
#define screen_table_state \
    (*(int near *)((unsigned char near *)&menu_display_data + \
                   QMAJIK_MENU_LABEL_COUNTER_OFFSET))
#define screen_entry_count \
    QMAJIK_MENU_LIST_COUNT_NEAR(menu_display_data)

/* Empty the menu-slot table: blank each filled entry's text, drop its
   record, and reset both counters (the next-label counter at menu_display_data+3778
   and the filled-slot count at +3780). */
int clear_screen_entries(void)
{
    register int index;

    for (index = 0; index < screen_entry_count; ++index) {
        screen_entries[index].target.storage = 0L;
        strcpy(screen_entries[index].text, menu_empty_text);
    }
    screen_table_state = 0;
    screen_entry_count = 0;
    return 0;
}

#undef menu_empty_text
#undef screen_entry_count
#undef screen_table_state
#undef screen_entries
#endif


#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_SECONDARY
enum screen_clear_rule {
    SCREEN_CLEAR_CGA_COLOUR_CLASS = 2,
    SCREEN_CLEAR_CGA_GRAPHICS_MODE = 4,
    SCREEN_CLEAR_FIRST_ROW = 1,
    SCREEN_CLEAR_COLUMNS = 24,
    SCREEN_CLEAR_COPY_OPERATION = 0
};

extern unsigned char video_class;
#define screen_display \
    (*(qmajik_display_runtime far *) \
         ((unsigned char far *)&video_class - \
          QMAJIK_DISPLAY_SETUP_PREFIX_BYTES))

/* Blank the screen rows a menu page will use: video class 2 resets the
   mode and redraws the border; otherwise the wipe image blanks each of
   the 24 cells across every requested row. */
int clear_screen_rows(int rows)
{
    register int row;
    register int column;

    if (screen_display.video_class == SCREEN_CLEAR_CGA_COLOUR_CLASS) {
        setgraphmode(SCREEN_CLEAR_CGA_GRAPHICS_MODE);
        draw_layered_viewport_border();
    } else {
        for (row = SCREEN_CLEAR_FIRST_ROW;
             row < rows + SCREEN_CLEAR_FIRST_ROW; ++row)
            for (column = 0; column < SCREEN_CLEAR_COLUMNS; ++column)
                putimage((column + 1) * screen_display.cell_width,
                         screen_display.cell_height * row,
                         shared_game_state.view_wipe_image,
                         SCREEN_CLEAR_COPY_OPERATION);
    }
    return 0;
}

#undef screen_display
#endif


#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_TERTIARY
/* Run the five per-draw stages in order over one context. */
int refresh_creature_panel(void far *context)
{
    process_stage_one(context);
    process_stage_two(context);
    process_stage_three(context);
    process_stage_four(context);
    process_stage_five(context);
    return 0;
}
#endif
/* ===== End inlined source: screenui.c ===== */
#undef QMAJIK_PART

/* ===== Begin inlined source: viewport.c ===== */
#include "qapi.h"
#include "gstate.h"
#include "menudata.h"
/* Map-view snapshot before a menu page, recovered from MAJIK.EXE. */

extern unsigned char video_class;
enum terrain_snapshot_rule {
    TERRAIN_SNAPSHOT_REBUILD_VIDEO_CLASS = 2
};
#define display_mode_value (*(int far *)&video_class)
/* The view corner (0x4_0684/0x4_0686). */
#define view_row (*(int far *)(QMAJIK_GAME_DATA_BASE + 276U))
#define view_column (*(int far *)(QMAJIK_GAME_DATA_BASE + 278U))
/* The terrain grid pointer at DGROUP+0x13b (0x4_06AB). */
#define terrain_rows \
    (*(qmajik_display_grid_row far * near *)(QMAJIK_GAME_DATA_BASE + QMAJIK_TERRAIN_POINTER_OFFSET))

#define screen_cells \
    (*(int near (*)[QMAJIK_SCREEN_CELL_COLUMNS][QMAJIK_SCREEN_CELL_ROWS])((unsigned char near *)&menu_display_data + 3782))

/* Copy the glyphs a menu page will cover into the save buffer at
   menu_display_data+3782, one word a square, for redraw_screen_rows to restore.
   Map rows run across the screen, so the inner loop walks the 24 view
   rows and `width` counts the covered view columns; squares past the
   map's edge save as blanks. Video class 2 rebuilds its view instead
   and skips the copy. */
int copy_visible_terrain(int width)
{
    register int column;
    register int row;

    if (display_mode_value != TERRAIN_SNAPSHOT_REBUILD_VIDEO_CLASS) {
        for (column = 0; column < width; ++column) {
            for (row = 0; row < QMAJIK_SCREEN_CELL_COLUMNS; ++row) {
                if (view_row + row > QMAJIK_LAST_MAP_ROW || view_column + column > QMAJIK_LAST_MAP_COLUMN)
                    screen_cells[row][column] = ' ';
                else
                    screen_cells[row][column] =
                        terrain_rows[view_row + row]
                            .cells[view_column + column].glyph;
            }
        }
    }
    return 0;
}

#undef terrain_rows
#undef view_column
#undef view_row
#undef display_mode_value
/* ===== End inlined source: viewport.c ===== */
/* ===== Begin inlined source: redraw.c ===== */
#include "qapi.h"
#include "gstate.h"
#include "menudata.h"
/* Screen-grid redraw recovered from MAJIK.EXE. */

extern unsigned char video_class;
extern int far viewport_left;
extern int far viewport_top;
extern int far viewport_right;
extern int far viewport_bottom;
#define display_mode_value (*(int far *)&video_class)
/* Pixel steps of one square, from the display block (0x5_22cb/0x5_22e3). */
#define step_across (*(int far *)(&video_class + 26U))
#define step_down (*(int far *)(&video_class + 50U))
/* The wipe image at DGROUP+0x110 (0x4_0680) that blanks one square. */
#define screen_image \
    (*(void far * near *)(QMAJIK_GAME_DATA_BASE + 272U))
/* DGROUP+0x60: the one-character string a glyph is drawn through. */
#define output_glyph (*(unsigned char far *)(QMAJIK_GAME_DATA_BASE + 96U))


#define redraw_screen_cells \
    (*(int near (*)[QMAJIK_SCREEN_CELL_COLUMNS][QMAJIK_SCREEN_CELL_ROWS])((unsigned char near *)&menu_display_data + 3782))

/* Restore the map squares a menu page covered. Video class 2 rebuilds
   the whole view instead (handing refresh_creature_panel the hero pointer
   packed as a long); otherwise each saved cell -- glyph in the low
   byte, colour in the high -- is wiped and redrawn from the copy that
   viewport.c parked at menu_display_data+3782. Map rows run across the screen, so
   the outer loop steps screen rows and the inner one the 24 columns. */
int redraw_screen_rows(int rows)
{
    register int row;
    register int column;

    if (display_mode_value == 2) {
        setgraphmode(0);
        settextjustify(0, 2);
        setusercharsize(1, 1, 1, 1);
        settextstyle(0, 0, 0);
        setusercharsize(viewport_left, viewport_right,
                        viewport_top, viewport_bottom);
        settextstyle(0, 0, 0);
        draw_dungeon_level_heading();
        refresh_creature_panel(
            *(long far *)&shared_game_state.hero);
        redraw_map_viewport(shared_game_state.view_top,
                            shared_game_state.view_left, 1);
    } else {
        for (row = 0; row < rows; ++row) {
            for (column = 0; column < QMAJIK_SCREEN_CELL_COLUMNS; ++column) {
                putimage((column + 1) * step_across,
                                  (row + 1) * step_down,
                                  screen_image, 0);
                if ((output_glyph =
                         *(unsigned char *)&redraw_screen_cells[column][row] & QMAJIK_LOW_BYTE_MASK)
                    != ' ') {
                    moveto((column + 1) * step_across,
                           (row + 1) * step_down);
                    draw_game_text(redraw_screen_cells[column][row] >> 8,
                                       &output_glyph);
                }
            }
        }
    }
    return 0;
}


#undef output_glyph
#undef screen_image
#undef step_down
#undef step_across
#undef display_mode_value
/* ===== End inlined source: redraw.c ===== */
#define prepare_menu_list copy_visible_terrain
#define begin_menu_page clear_screen_rows
#define finish_menu_list redraw_screen_rows
/* ===== Begin inlined source: menulist.c ===== */
#include "qapi.h"
#include "gstate.h"
#include "menus.h"
#include "menudata.h"
/* Paged record-selection list recovered from MAJIK.EXE. */

enum menu_list_layout {
    MENU_LIST_LAST_KEY_STATE_OFFSET = 96
};

enum menu_list_rule {
    MENU_LIST_PAGE_ENTRIES = 14,
    MENU_LIST_PAGING_THRESHOLD = 15,
    MENU_LIST_PAGED_LAYOUT_LIMIT = 16,
    MENU_LIST_SINGLE_PAGE_EXTRA_LINE = 1,
    MENU_LIST_FIRST_DISPLAY_LINE = 1,
    MENU_LIST_CHARACTER_HEIGHT_DIVISOR = 2,
    MENU_LIST_LINE_TOP_PADDING = 5,
    MENU_LIST_MAXIMUM_TEXT_WIDTH = 56,
    MENU_LIST_ESCAPE_KEY = 27,
    MENU_LIST_FULL_PAGE_KEY = '?',
    MENU_LIST_NEXT_PAGE_KEY = ' ',
    MENU_LIST_PREVIOUS_PAGE_KEY = '-'
};

typedef unsigned char menu_selection_key;


#define menu_list_count \
    QMAJIK_MENU_LIST_COUNT_NEAR(menu_display_data)
#define menu_list_names \
    (*(char far * near (*)[QMAJIK_MENU_ENTRY_CAPACITY]) \
         ((unsigned char near *)&menu_display_data + \
          QMAJIK_MENU_LABEL_DATA_OFFSET))
#define menu_list_entries \
    (*(qmajik_menu_entry near (*)[QMAJIK_MENU_ENTRY_CAPACITY]) \
         ((unsigned char near *)&menu_display_data + \
          QMAJIK_MENU_ENTRY_DATA_OFFSET))

extern unsigned char video_class;
extern char far shared_message_buffer[];
#define menu_list_screen                                             \
    (*(qmajik_display_runtime far *)                                 \
         ((unsigned char far *)&video_class - QMAJIK_DISPLAY_SETUP_PREFIX_BYTES))
#define menu_list_buffer shared_message_buffer
/* DGROUP+0x60: the one-character string the key echo draws through. */
#define menu_list_last_key \
    (*(unsigned char far *)(QMAJIK_GAME_DATA_BASE + \
                            MENU_LIST_LAST_KEY_STATE_OFFSET))


/* Show the "[a - x]" prompt for the current menu list and read the pick.
   '?' opens the full page view (fourteen entries a page, SPACE and '-'
   turn pages, entries clipped to fifty-six characters); the key echoes
   through the one-character buffer at DGROUP+0x60. Answers the record
   whose entry key matches, or null. */
void far *select_menu_list_record(char far *prompt,
                                  int open_full_page_immediately)
{
    int line;
    int last_index;
    int text_width;
    int page_layout_limit;
    int full_page_opened;
    void far *selected_record;
    menu_selection_key key;
    register int index;
    register int first_index;

    if (menu_list_count == 0)
        return 0;

    key = 0;
    full_page_opened = 0;
    if (open_full_page_immediately == 0) {
        strcpy(menu_list_buffer, prompt);
        strcat(menu_list_buffer, menu_list_open_text);
        strcat(menu_list_buffer, menu_list_names[0]);
        strcat(menu_list_buffer, menu_list_separator_text);
        strcat(menu_list_buffer,
                    menu_list_names[menu_list_count - 1]);
        strcat(menu_list_buffer, menu_list_close_text);
        write_message_line(menu_list_buffer);
        key = (unsigned char)read_key_code();
        menu_list_last_key = key;
        draw_game_text(menu_list_screen.text_colour,
                       &menu_list_last_key);
    } else {
        key = MENU_LIST_FULL_PAGE_KEY;
    }

    first_index = 0;
    last_index = menu_list_count > MENU_LIST_PAGE_ENTRIES
                     ? MENU_LIST_PAGE_ENTRIES
                     : menu_list_count - 1;
    page_layout_limit = menu_list_count > MENU_LIST_PAGING_THRESHOLD
                            ? MENU_LIST_PAGED_LAYOUT_LIMIT
                            : menu_list_count +
                                  MENU_LIST_SINGLE_PAGE_EXTRA_LINE;
    prepare_menu_list(page_layout_limit);

    while (key == MENU_LIST_FULL_PAGE_KEY) {
        begin_menu_page(page_layout_limit);
        line = MENU_LIST_FIRST_DISPLAY_LINE;
        full_page_opened = 1;
        index = first_index;
        while (index < last_index + 1) {
            text_width = 0;
            moveto(
                menu_list_screen.cell_width,
                (menu_list_screen.character_height /
                     MENU_LIST_CHARACTER_HEIGHT_DIVISOR +
                 MENU_LIST_LINE_TOP_PADDING) * line++ +
                    menu_list_screen.cell_height);
            sprintf(menu_list_buffer,
                             menu_list_entry_format,
                             &menu_list_entries[index].text[0]);
            text_width = strlen(menu_list_buffer);
            draw_game_text(menu_list_screen.text_colour,
                           menu_list_buffer);
            if (menu_list_entries[index].target.record == 0)
                break;
            sprintf(
                menu_list_buffer, menu_list_entry_format,
                format_item_display_name(
                    menu_list_entries[index].target.record));
            text_width += strlen(menu_list_buffer);
            if (text_width > MENU_LIST_MAXIMUM_TEXT_WIDTH)
                menu_list_buffer[
                    strlen(menu_list_buffer) -
                    (text_width - MENU_LIST_MAXIMUM_TEXT_WIDTH)] = 0;
            draw_game_text(menu_list_screen.text_colour,
                           menu_list_buffer);
            ++index;
        }

        strcpy(menu_list_buffer, prompt);
        /* The prompt shares the "[" suffix of the compact opener. */
        strcat(menu_list_buffer,
               menu_list_prompt_text);
        strcat(menu_list_buffer, menu_list_names[first_index]);
        strcat(menu_list_buffer, menu_list_separator_text);
        strcat(menu_list_buffer, menu_list_names[last_index]);
        if (menu_list_count > MENU_LIST_PAGING_THRESHOLD)
            strcat(menu_list_buffer, menu_list_more_text);
        strcat(menu_list_buffer, menu_list_page_close_text);
        write_message_line(menu_list_buffer);
        key = (unsigned char)read_and_echo_key();
        menu_list_last_key = key;
        draw_game_text(menu_list_screen.text_colour,
                       &menu_list_last_key);

        if (key == MENU_LIST_ESCAPE_KEY)
            break;
        if (key == MENU_LIST_NEXT_PAGE_KEY &&
            menu_list_count > MENU_LIST_PAGING_THRESHOLD) {
            {
                if (last_index + MENU_LIST_PAGE_ENTRIES <=
                    menu_list_count - 1) {
                    last_index += MENU_LIST_PAGE_ENTRIES;
                    first_index += MENU_LIST_PAGE_ENTRIES;
                } else {
                    last_index = menu_list_count - 1;
                    first_index = last_index - MENU_LIST_PAGE_ENTRIES;
                }
            }
        } else {
            if (key != MENU_LIST_PREVIOUS_PAGE_KEY ||
                menu_list_count <= MENU_LIST_PAGING_THRESHOLD)
                break;
            {
                if (first_index - MENU_LIST_PAGE_ENTRIES >= 0) {
                    first_index -= MENU_LIST_PAGE_ENTRIES;
                    last_index -= MENU_LIST_PAGE_ENTRIES;
                } else {
                    first_index = 0;
                    last_index = first_index + MENU_LIST_PAGE_ENTRIES;
                }
            }
        }
        key = MENU_LIST_FULL_PAGE_KEY;
    }

    selected_record = 0;
    index = 0;
    while (index < menu_list_count) {
        if (menu_list_entries[index].text[0] == key) {
            selected_record = menu_list_entries[index].target.record;
            break;
        }
        ++index;
    }
    if (full_page_opened == 1)
        finish_menu_list(page_layout_limit);
    return selected_record;
}

#undef menu_list_entries
#undef menu_list_names
#undef menu_list_count

#undef menu_list_last_key
#undef menu_list_buffer
#undef menu_list_screen
/* ===== End inlined source: menulist.c ===== */
#undef finish_menu_list
#undef begin_menu_page
#undef prepare_menu_list

#define begin_selection_page copy_visible_terrain
#define prepare_selection_page clear_screen_rows
#define finish_selection_page redraw_screen_rows
/* ===== Begin inlined source: selmenu.c ===== */
#include "qapi.h"
#include "gstate.h"
#include "effects.h"
#include "menus.h"
#include "menudata.h"
/* Keyed actor-selection menu recovered from MAJIK.EXE. */

#define selection_count \
    QMAJIK_MENU_LIST_COUNT_NEAR(menu_display_data)
#define selection_labels \
    (*(char far * near (*)[1]) \
         ((unsigned char near *)&menu_display_data + \
          QMAJIK_MENU_LABEL_DATA_OFFSET))
#define selection_entries \
    (*(qmajik_menu_entry near (*)[1]) \
         ((unsigned char near *)&menu_display_data + \
          QMAJIK_MENU_ENTRY_DATA_OFFSET))
extern unsigned char video_class;
extern unsigned char master_variant_table_end;
extern char far shared_message_buffer[];
/* The master variant table, anchored on the public behind it. */
#define selection_definitions \
    ((qmajik_action_definition far *) \
         (&master_variant_table_end - \
          QMAJIK_MASTER_VARIANT_TABLE_BACK_OFFSET))
#define SELECTION_DEFINITION_DETAIL(definition) \
    ((definition)->definition_parameters[QMAJIK_ACTION_DETAIL_PARAMETER_INDEX])
/* Display-block words (catalog 12): step across, text colour, step
   down, char height. */
#define selection_screen \
    (*(qmajik_display_runtime far *) \
         ((unsigned char far *)&video_class - \
          QMAJIK_DISPLAY_SETUP_PREFIX_BYTES))
#define selection_x selection_screen.cell_width
#define selection_color selection_screen.text_colour
#define selection_y_base selection_screen.cell_height
#define selection_y_step selection_screen.character_height
/* DGROUP+0x60: the one-character string the key echo draws through. */
#define selection_key_echo shared_game_state.glyph_echo.bytes[0]
#define selection_message shared_message_buffer



enum ability_selection_rule {
    QMAJIK_SELECTION_COMPACT_ENTRY_LIMIT = 15,
    QMAJIK_SELECTION_FULL_PAGE_LIMIT = 16,
    QMAJIK_SELECTION_ROW_PADDING = 5,
    QMAJIK_SELECTION_OPEN_OFFSET = 5085,
    QMAJIK_SELECTION_SEPARATOR_OFFSET = 5088,
    QMAJIK_SELECTION_ENTRY_FORMAT_OFFSET = 5101,
    QMAJIK_SELECTION_CLOSE_OFFSET = 5142,
    QMAJIK_SELECTION_DETAIL_FORMAT_OFFSET = 5150
};


/* Show the "[a - x ? esc]" prompt for the current selection list and
   read the pick; '?' draws the full page. Entries whose record kind has
   the top bit set also print the master-variant name, with its detail
   number when show_details asks ("%s (%d)"). Answers the picked entry's
   record, or null. */
qmajik_pool_record far *select_ability_from_menu(
    char far *prompt, int show_details)
{
    int displayed;
    int page_limit;
    qmajik_pool_record far *selected_actor;
    char key;
    register int index;
    register int search;

    displayed = 0;
    if (selection_count == 0)
        return 0;

    strcpy(selection_message, prompt);
    strcat(selection_message, menu_list_open_text);
    strcat(selection_message, selection_labels[0]);
    strcat(selection_message, menu_list_separator_text);
    strcat(selection_message,
                selection_labels[selection_count - 1]);
    strcat(selection_message, menu_selection_close);
    write_message_line(selection_message);
    key = read_key_code();
    selection_key_echo = key;
    draw_game_text(selection_color, &selection_key_echo);
    page_limit = selection_count > QMAJIK_SELECTION_COMPACT_ENTRY_LIMIT
        ? QMAJIK_SELECTION_FULL_PAGE_LIMIT : selection_count + 1;

    while (key == '?') {
        begin_selection_page(page_limit);
        prepare_selection_page(page_limit);
        displayed = 1;

        for (index = 0; index < selection_count; ++index) {
            moveto(
                selection_x,
                selection_y_base +
                    (selection_y_step / 2 + QMAJIK_SELECTION_ROW_PADDING) *
                        (index + 1));
            sprintf(
                selection_message, menu_list_entry_format,
                (char far *)&selection_entries[index]);
            draw_game_text(selection_color, selection_message);

            if (selection_entries[index].target.record != 0) {
                selected_actor = selection_entries[index].target.record;
                if ((selected_actor->kind & QMAJIK_MASTER_VARIANT_MARK) != 0) {
                    if (show_details != 0) {
                        sprintf(
                            selection_message, menu_selection_detail_format,
                            selection_definitions[
                                selected_actor->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK]
                                .name,
                            SELECTION_DEFINITION_DETAIL(
                                &selection_definitions[
                                    selected_actor->kind &
                                    QMAJIK_MASTER_VARIANT_INDEX_MASK]));
                    } else {
                        sprintf(
                            selection_message, menu_list_entry_format,
                            selection_definitions[
                                selected_actor->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK]
                                .name);
                    }
                    draw_game_text(selection_color, selection_message);
                }
            }
        }

        strcpy(selection_message, prompt);
        strcat(selection_message, menu_list_open_text);
        strcat(selection_message, selection_labels[0]);
        strcat(selection_message, menu_list_separator_text);
        strcat(selection_message,
                    selection_labels[selection_count - 1]);
        strcat(selection_message, menu_selection_close);
        write_message_line(selection_message);
        key = read_key_code();
        selection_key_echo = key;
        draw_game_text(selection_color, &selection_key_echo);
    }

    selected_actor = 0;
    for (search = 0; search < selection_count; ++search) {
        if (selection_entries[search].text[0] == key) {
            selected_actor = selection_entries[search].target.record;
            break;
        }
    }

    if (displayed == 1)
        finish_selection_page(page_limit);
    return selected_actor;
}

#undef menu_selection_detail_format
#undef menu_list_entry_format
#undef menu_selection_close
#undef menu_list_separator_text
#undef menu_list_open_text
#undef selection_entries
#undef selection_labels
#undef selection_count


#undef selection_message
#undef selection_key_echo
#undef selection_y_step
#undef selection_y_base
#undef selection_color
#undef selection_x
#undef selection_definitions
#undef SELECTION_DEFINITION_DETAIL
#undef selection_screen
/* ===== End inlined source: selmenu.c ===== */
#undef finish_selection_page
#undef prepare_selection_page
#undef begin_selection_page
/* ===== Begin inlined source: step.c ===== */
#include "qapi.h"
#include "gstate.h"
#include "menudata.h"
/* One-cell object movement, collision, and terrain handling. */

enum step_rule {
    STEP_OVERLOAD_EFFECT_MULTIPLIER = 10,
    STEP_OVERLOAD_ALLOWANCE = 50,
    STEP_WAKE_ROLL_FACES = 10,
    STEP_WAKE_ROLL_AT_LEAST = 7,
    STEP_MINIMUM_ACTION_COST = 1,
    STEP_DIGGING_TOOL_VARIANT = 3,
    STEP_EMPTY_MESSAGE_BYTES = 1
};

#define STEP_DIGGING_TOOL_OFFSET 16226U
#define STEP_CELL_TRANSITION_MODE 1L

extern unsigned char movement_and_startup_data;
extern unsigned char floor_list_table;
extern unsigned char item_definition_data;
/* Per-direction steps (0x4_0580/0x4_0594); direction 5 is "stay". */
#define step_column_delta (shared_game_state.column_steps)
#define step_row_delta (shared_game_state.row_steps)
#define step_world (shared_game_state.grid)
/* The hero pointer at DGROUP+0x143 (0x4_06B3). */
#define step_hero \
    (shared_game_state.hero)
/* The owner/floor list table (0x4_0ACA) and creature list table
   (0x4_0ACE), anchored on the public between them. */
#define step_floor_lists \
    (*(volatile unsigned long far * far *)&floor_list_table)
#define step_creature_lists \
    (*(volatile unsigned long far * far *) \
         (&floor_list_table + QMAJIK_FAR_POINTER_BYTES))
#define step_kind_tables \
    ((qmajik_item_kind far * far *)(&item_definition_data + QMAJIK_ITEM_CLASS_POINTER_TABLE_OFFSET))
/* The digging tool's kind entry and the variant that can cut walls. */
#define digging_tool_kind \
    (*(qmajik_item_kind far *)(&item_definition_data + STEP_DIGGING_TOOL_OFFSET))



/* Try to move a creature one square. In order: overload collapse (load
   above the scaled strength-effect total plus its fixed allowance);
   wall-clingers need an adjacent wall to push off; an occupied square
   means an attack for the hero -- a sleeping occupant may wake (3 in
   ten), losing the casting state as "the spellcast was interrupted"; a
   blocked square offers an on-operate handler on the floor record's contents
   or a dig with the digging tool in hand (kind entry item_definition_data+16226,
   digging variant), rolled against the strength-effect total; an open square
   moves the creature. Walled and wall terrain block; a wall-passage effect
   passes walled terrain. Answers 1 when the turn was spent. */
int object_attempt_step(object, direction)
qmajik_actor far *object;
unsigned char direction;
{
    int old_column;
    int old_row;
    int direction_or_speed;
    int terrain;
    unsigned long occupant_address;
    unsigned long feature_address;
    qmajik_item far *tool;
    register int row;
    register int column;

    if ((object->modes & QMAJIK_CREATURE_FLYING) != 0)
        return move_actor_direction(object, direction);

    if (object == step_hero || object->leader != 0) {
        if (actor_weight(object) >
            total_actor_effect(
                object, QMAJIK_TAG_STRENGTH,
                object->stats->base_stats[0]) *
                    STEP_OVERLOAD_EFFECT_MULTIPLIER +
                STEP_OVERLOAD_ALLOWANCE) {
            if (object == step_hero) {
                write_message_line(menu_collapse_focus_message);
            } else {
                if (find_visible_actor(
                        step_hero->row,
                        step_hero->column,
                        object->row, object->column) != 0)
                    write_message_line(menu_collapse_seen_message);
            }
            goto charged_success;
        }
    }

    if ((object->modes & QMAJIK_CREATURE_WALL_CLINGING) != 0) {
        column = object->column + step_column_delta[direction];
        row = object->row + step_row_delta[direction];
        if ((occupant_address = step_creature_lists[
                step_world[row][column].creature]) != 0 &&
            object == step_hero)
            goto attack;

        for (direction_or_speed = QMAJIK_DIRECTION_SOUTHWEST;
             direction_or_speed < QMAJIK_DIRECTION_TABLE_ENTRIES;
             ++direction_or_speed) {
            if (direction_or_speed != QMAJIK_DIRECTION_CENTER) {
                terrain = step_world[
                    object->row + step_row_delta[direction_or_speed]]
                    [object->column +
                     step_column_delta[direction_or_speed]].terrain;
                if (terrain == QMAJIK_TERRAIN_WALLED ||
                    terrain == QMAJIK_TERRAIN_WALL) {
                    if (object == step_hero) {
                        write_message_line(menu_push_wall_focus_message);
                    } else if (find_visible_actor(
                                   step_hero->row,
                                   step_hero->column,
                                   object->row, object->column) != 0) {
                        write_message_line(menu_push_wall_seen_message);
                    }
                    break;
                }
            }
        }

        if (direction_or_speed == QMAJIK_DIRECTION_TABLE_ENTRIES) {
            if (object == step_hero) {
                write_message_line(menu_dangling_message);
                goto charge_and_fail;
            }
            return 0;
        }
    }

    old_column = object->column;
    old_row = object->row;
    column = old_column + step_column_delta[direction];
    row = old_row + step_row_delta[direction];

    if ((object->modes & QMAJIK_CREATURE_SCANS_FLOOR) != 0 &&
        scan_actor_cell_objects(object) == 0)
        return 1;

    if ((occupant_address = step_creature_lists[
            step_world[row][column].creature]) != 0) {
        if (object == step_hero)
            goto collision_gate;
        if ((qmajik_actor far *)occupant_address == step_hero)
            goto collision_gate;
        if (object->leader != 0 &&
            ((qmajik_actor far *)occupant_address)->leader != 0)
            goto collision_gate;

        if (random_below(STEP_WAKE_ROLL_FACES) >= STEP_WAKE_ROLL_AT_LEAST)
            return 0;
        row = ((qmajik_actor far *)occupant_address)->state_flags;
        set_record_state(
            (qmajik_actor far *)occupant_address, QMAJIK_CREATURE_HUNTING);
        if (((qmajik_actor far *)occupant_address)->leader == 0)
            return 0;
        if ((row & QMAJIK_CREATURE_CASTING) == 0)
            return 0;
        if (find_visible_actor(
                step_hero->row, step_hero->column,
                ((qmajik_actor far *)occupant_address)->row,
                ((qmajik_actor far *)occupant_address)->column) == 0)
            return 0;
        write_message_line(menu_interrupted_message);
        return 0;
    }

    goto move_or_special;

collision_gate:
    if (object != step_hero)
        return 0;

attack:
    if (resolve_actor_attack(
            object, (qmajik_actor far *)occupant_address) != 0) {
        play_sound_effect(QMAJIK_SOUND_CRASH_LAYERED);
        melee_apply_hit_damage(object, (qmajik_actor far *)occupant_address);
    }
    direction_or_speed = attack_speed_tier(object);
    object->stored_moves +=
        pace_after_effects(object) / direction_or_speed +
            STEP_MINIMUM_ACTION_COST;
    return 1;

move_or_special:
    if (cell_accepts_object(row, column) != 0)
        goto move_object;
    if (step_world[row][column].terrain == QMAJIK_TERRAIN_WALLED &&
        find_record_by_kind(object->effects, QMAJIK_EFFECT_WALL_PASSAGE) != 0)
        goto move_object;
    if (object != step_hero)
        goto charged_failure;

    if (step_world[row][column].terrain != QMAJIK_TERRAIN_WALLED &&
        step_world[row][column].terrain != QMAJIK_TERRAIN_WALL)
        goto dispatch_door;

    tool = object->equipment_slots[QMAJIK_LEFT_HAND_SLOT];
    if (tool != 0 &&
        (step_kind_tables[tool->item_class] +
             tool->kind != &digging_tool_kind ||
         tool->variant != STEP_DIGGING_TOOL_VARIANT))
        tool = 0;
    if (tool == 0) {
        tool = object->equipment_slots[QMAJIK_RIGHT_HAND_SLOT];
        if (tool != 0 &&
            (step_kind_tables[tool->item_class] +
                 tool->kind != &digging_tool_kind ||
             tool->variant != STEP_DIGGING_TOOL_VARIANT))
            tool = 0;
    }

    if (tool != 0) {
        play_sound_effect(QMAJIK_SOUND_HISS_HIGH_RANDOM);
        write_message_line(menu_dig_attempt_message);
        if (random_below(QMAJIK_PERCENT_SCALE) <=
            total_actor_effect(
                object, QMAJIK_TAG_STRENGTH,
                object->stats->base_stats[0])) {
            write_message_line(menu_dig_success_message);
            trigger_cell_transition(STEP_CELL_TRANSITION_MODE, row, column);
        } else {
            write_message_line(menu_dig_tired_message);
        }
    } else {
        show_wall_collision_message(object, STEP_CELL_TRANSITION_MODE);
    }
    goto charged_failure;

dispatch_door:
    if ((feature_address = step_floor_lists[
             step_world[row][column].floor_list]) != 0)
        any_effect_handles(
            ((qmajik_pool_record far *)feature_address)->contents,
            QMAJIK_TAG_ON_OPERATE, object);

charged_failure:
    if (object != step_hero)
        return 0;

charge_and_fail:
    object->stored_moves += pace_after_effects(object);
    return 0;

move_object:
    detach_actor_from_cell(object);
    add_actor_to_cell(row, column, object);
    if (object == step_hero) {
        play_sound_effect(QMAJIK_SOUND_BURST_DESCENDING);
        if ((feature_address = step_floor_lists[
                 step_world[row][column].floor_list]) != 0)
            inspect_current_cell(
                (qmajik_pool_record far *)feature_address,
                STEP_CELL_TRANSITION_MODE);
    }

charged_success:
    object->stored_moves += pace_after_effects(object);
    return 1;
}

#undef digging_tool_kind
#undef step_kind_tables
#undef step_creature_lists
#undef step_floor_lists
#undef step_hero
#undef step_world
#undef step_row_delta
#undef step_column_delta
/* ===== End inlined source: step.c ===== */

#define QMAJIK_SEGMENT QMAJIK_SEGMENT_MENU_SYSTEM
/* ===== Begin inlined source: actmove.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Directional actor movement and collision handling recovered from MAJIK.EXE. */

/* Contextual row name for the canonical index-cell grid. */
typedef qmajik_index_cell movement_row[QMAJIK_MAP_COLUMNS];

extern unsigned char movement_and_startup_data;
extern unsigned char floor_list_table;
#define movement_column_delta ((int far *)(&movement_and_startup_data - 20))
#define movement_row_delta ((int far *)(&movement_and_startup_data))
#define movement_map \
    (*(movement_row far * far *)(QMAJIK_GAME_DATA_BASE + QMAJIK_GRID_POINTER_OFFSET))
#define movement_hero \
    (*(qmajik_actor far * far *) \
         (QMAJIK_GAME_DATA_BASE + QMAJIK_HERO_POINTER_OFFSET))
/* The floor-list table pointer stored at 0x40ACA: one far pointer (the
   square's floor chain head) per slot. */
#define movement_floor_lists \
    (*(unsigned long far * far *)&floor_list_table)

/* Contextual name for the canonical follow/wander effect. */
typedef qmajik_effect_record ai_tick_record;

enum actor_movement_rule {
    ACTOR_SEEK_MAXIMUM_DISTANCE_SQUARED = 225,
    ACTOR_SEEK_QUARRY_MAGNITUDE = 2,
    ACTOR_DIRECTION_MAXIMUM_STEPS = 4,
    ACTOR_QUARRY_ADJACENT_DISTANCE = 1,
    ACTOR_MOVEMENT_ROLL_FACES = 20,
    ACTOR_MOVEMENT_ROLL_UNDER = 11
};

#define npc_seek_or_despawn(actor, record)                              \
    release_bound_actor((struct actor_record far *)(actor),             \
                        (struct effect_record far *)(record))

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_EFFECT_ACTIONS
/* Turn tick of a follower's seek effect: act randomly while a kind-0x89
   (scrambled-movement) effect is attached; despawn/reseek when more
   than fifteen squares (squared distance 225) from the leader; switch
   the effect to handler 0x94 with magnitude 2 once a quarry is fixed;
   otherwise walk toward the goal square packed in the magnitude word. */
int npc_seek_wander_tick(qmajik_actor far *actor,
                         ai_tick_record far *record)
{
    register int target_row;
    register int target_column;

    if (find_record_by_kind(actor->effects, QMAJIK_EFFECT_CONFUSION) != 0)
        return choose_random_action(actor, record);

    if ((int)(((unsigned)actor->row - actor->leader->row) *
                  ((unsigned)actor->row - actor->leader->row) +
              ((unsigned)actor->column - actor->leader->column) *
                  ((unsigned)actor->column - actor->leader->column)) >
        ACTOR_SEEK_MAXIMUM_DISTANCE_SQUARED) {
        npc_seek_or_despawn(actor, record);
        actor->stored_moves++;
        return 1;
    }

    if (actor->quarry != 0 &&
        (actor->quarry->state_flags & QMAJIK_CREATURE_GONE) != 0)
        actor->quarry = 0;

    if (actor->quarry != 0) {
        record->handler = QMAJIK_HANDLER_FOLLOWER_POSITION;
        record->magnitude = ACTOR_SEEK_QUARRY_MAGNITUDE;
        actor->stored_moves++;
        return 1;
    }

    if (record->magnitude != 0 &&
        (actor->state_flags & QMAJIK_CREATURE_HUNTING) != 0) {
        target_row = record->magnitude & QMAJIK_LOW_BYTE_MASK;
        target_column = record->magnitude >> 8;
        try_actor_direction_fallbacks(
            actor, direction_from_delta(target_row - actor->row,
                                        target_column - actor->column));
        if (actor->row == target_row && actor->column == target_column)
            record->magnitude = 0;
    } else {
        update_actor_rest(actor);
    }
    return 1;
}
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_MENU_SYSTEM
/* Walk an actor up to four steps in a direction: stop early beside its
   quarry (55% roll), give up at sight-blocking squares unless a
   kind-0x87 effect lets it pass a doorway (terrain 3), play sound 10
   when the moving actor is visible from the hero's square, and charge
   the move to the actor's banked turn credit.  When the hero moves,
   inspect the floor chain of the landing square. */
int move_actor_direction(qmajik_actor far *actor, int direction)
{
    unsigned long other;
    int step;
    int starting_row;
    int starting_column;
    register int row;
    register int column;

    column = actor->column;
    row = actor->row;
    starting_column = column;
    starting_row = row;

    for (step = 0; step < ACTOR_DIRECTION_MAXIMUM_STEPS; ++step) {
        if (cell_accepts_object(row, column) != 0) {
            starting_row = row;
            starting_column = column;
            if (movement_hero != actor &&
                actor->quarry != 0 &&
                __abs__((int)actor->quarry->row - row) <=
                    ACTOR_QUARRY_ADJACENT_DISTANCE &&
                __abs__((int)actor->quarry->column - column) <=
                    ACTOR_QUARRY_ADJACENT_DISTANCE &&
                random_below(ACTOR_MOVEMENT_ROLL_FACES) <
                    ACTOR_MOVEMENT_ROLL_UNDER)
                break;
        }

        column = movement_column_delta[direction] + column;
        row = movement_row_delta[direction] + row;
        if (cell_transmits_sight(row, column) != 0)
            continue;

        if (movement_map[row][column].terrain != QMAJIK_TERRAIN_WALLED ||
            find_record_by_kind(
                actor->effects, QMAJIK_EFFECT_WALL_PASSAGE) == 0) {
            if (step == 0 && movement_hero != actor)
                return 0;

            if (random_below(ACTOR_MOVEMENT_ROLL_FACES) <
                    ACTOR_MOVEMENT_ROLL_UNDER &&
                find_visible_actor(
                    movement_hero->row,
                    movement_hero->column,
                    actor->row, actor->column) != 0)
                play_sound_effect(QMAJIK_SOUND_NOISE_LONG);

            detach_actor_from_cell(actor);
            add_actor_to_cell(starting_row, starting_column, actor);
            actor->stored_moves += pace_after_effects(actor);
            if (movement_hero != actor)
                return 1;

            if ((other = movement_floor_lists[
                     movement_map[row][column].floor_list]) == 0)
                return 1;
            inspect_current_cell(other, 1L);
            return 1;
        }
    }

    if (cell_accepts_object(row, column) == 0) {
        row = starting_row;
        column = starting_column;
    }
    detach_actor_from_cell(actor);
    add_actor_to_cell(row, column, actor);

    if (random_below(ACTOR_MOVEMENT_ROLL_FACES) <
            ACTOR_MOVEMENT_ROLL_UNDER &&
        find_visible_actor(
            movement_hero->row,
            movement_hero->column,
            actor->row, actor->column) != 0)
        play_sound_effect(QMAJIK_SOUND_NOISE_LONG);

    if (movement_hero == actor) {
        if ((other = movement_floor_lists[
                 movement_map[row][column].floor_list]) != 0)
            inspect_current_cell(other, 1L);
    }
    actor->stored_moves += pace_after_effects(actor);
    return 1;
}
#endif

#undef movement_floor_lists
#undef movement_hero
#undef movement_map
#undef movement_row_delta
#undef movement_column_delta
/* ===== End inlined source: actmove.c ===== */
#undef QMAJIK_SEGMENT

/* ===== Begin inlined source: position.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Record-position selection recovered from MAJIK.EXE. */

/* The hero pointer at DGROUP+0x143 (0x4_06B3). */
#define active_record \
    (*(void far * near *)(QMAJIK_GAME_DATA_BASE + QMAJIK_HERO_POINTER_OFFSET))

/* Choose the square a record's action aims at: the hero -- or a steered
   creature in state 0x4 -- picks interactively; a creature with a quarry
   aims at the quarry's square; anything else aims at its own. Answers
   what pick_map_target answers, 1 for a quarry, 0 for the fallback. */
int resolve_record_position(qmajik_actor far *record,
                            unsigned far *row, unsigned far *column)
{
    if (active_record == record ||
        (record->leader != 0 &&
         (record->state_flags & QMAJIK_CREATURE_CASTING) != 0))
        return pick_map_target(record, row, column);
    if (record->quarry != 0) {
        *row = record->quarry->row;
        *column = record->quarry->column;
        return 1;
    }
    *row = record->row;
    *column = record->column;
    return 0;
}

#undef active_record
/* ===== End inlined source: position.c ===== */
/* ===== Begin inlined source: throwcmd.c ===== */
#include "qapi.h"
#include "gstate.h"
#include "menus.h"
#include "menudata.h"
/* Item-throw command. Recovered from MAJIK.EXE. */
/* T throw-item action recovered from MAJIK.EXE. */

#define action_blocked_message \
    QMAJIK_MENU_ACTION_BLOCKED_NEAR(menu_display_data)



/* t command: pick an item and a target square, split one off a stack
   when needed, then hand the flight to start_item_flight. Tag 0x3eb lets
   a held item refuse to leave the hand; 0x3ee runs its departure. */
int throw_item(qmajik_actor far *actor)
{
    qmajik_item far *item;
    qmajik_item far *thrown;
    qmajik_pool_record far *quantity;
    unsigned int far *row_pointer;
    unsigned int far *column_pointer;
    unsigned int row;
    unsigned int column;

    if (actor == shared_game_state.hero &&
        (actor->modes & 4) != 0) {
        write_message_line(action_blocked_message);
        goto failed;
    }

    row = actor->row;
    column = actor->column;
    row_pointer = &row;
    column_pointer = &column;
    if (actor->equipment_slots == 0)
        goto no_hands;

    item = notify_matching_items(actor, 0, 0);
    if (item == 0)
        goto nothing_thrown;
    if (resolve_record_position(actor, row_pointer,
                                column_pointer) == 0) {
        write_message_line(menu_throw_aborted);
        goto failed;
    }

    if ((actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] == item &&
         run_tag_items(actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT],
                                     QMAJIK_TAG_FASTENED_ITEM) != 0) ||
        (actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] == item &&
         actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] != item &&
         run_tag_items(actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT],
                                     QMAJIK_TAG_FASTENED_ITEM) != 0)) {
        actor->stored_moves += pace_after_effects(actor);
        goto succeeded;
    }

    quantity = find_record_by_kind(item->effects, 10);
    if (quantity == 0 || quantity->magnitude == 1) {
        if (actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] != item &&
            actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] != item) {
            /* Fumble roll: d100 against six times the effect-0x41e
               total over the second base stat. */
            if (random_below(100) >
                total_actor_effect(actor, QMAJIK_TAG_DEXTERITY,
                                   actor->stats->base_stats[QMAJIK_FUMBLE_BASE_STAT_INDEX]) * 6) {
                write_message_line(menu_drop_twitch);
                place_current_linked_target(actor);
            }
            unlink_actor_node(actor, item);
        }
        if (actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] == item) {
            actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] = 0;
            if (actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] == item)
                actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] = 0;
        }
        if (actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] == item)
            actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] = 0;

        item->row = actor->row;
        item->column = actor->column;
        thrown = item;
    } else {
        --quantity->magnitude;
        thrown = clone_object_record(item);
        thrown->row = actor->row;
        thrown->column = actor->column;
        quantity = find_record_by_kind(thrown->effects, 10);
        if (thrown->effects == quantity)
            thrown->effects = quantity->next;
        unlink_node(quantity);
        free_record_chain(quantity);
    }

    write_message_line(menu_throw_succeeded);
    run_tag_items(item, QMAJIK_TAG_DEPARTURE);
    start_item_flight(actor, thrown, *row_pointer, *column_pointer);
    refresh_actor_view_edges(actor);
    actor->stored_moves += pace_after_effects(actor) / 2 + 1;

succeeded:
    return 1;

nothing_thrown:
    write_message_line(menu_throw_nothing);
    goto failed;

no_hands:
    write_message_line(menu_read_no_hands);

failed:
    return 0;
}

#undef menu_read_no_hands
#undef menu_throw_nothing
#undef menu_throw_succeeded
#undef menu_drop_twitch
#undef menu_throw_aborted
#undef action_blocked_message

#undef special_shared
/* ===== End inlined source: throwcmd.c ===== */
#undef special_shared
#define clear_item_notification_context clear_screen_entries
#define notify_item add_text_list_entry
#define finish_item_notifications select_menu_list_record
/* ===== Begin inlined source: itemnote.c ===== */
#include "qapi.h"
#include "actors.h"
#include "menus.h"
#include "menudata.h"
/* Definition-filtered item notification recovered from MAJIK.EXE. */

extern unsigned char item_definition_data;
#define itemnote_class_tables \
    ((qmajik_item_kind far * far *) \
         (&item_definition_data + QMAJIK_ITEM_CLASS_POINTER_TABLE_OFFSET))

#define primary_item_context \
    (*(void far * near *)((unsigned char near *)&menu_display_data + \
                         QMAJIK_MENU_RIGHT_HAND_LABEL_OFFSET))
#define secondary_item_context \
    (*(void far * near *)((unsigned char near *)&menu_display_data + \
                         QMAJIK_MENU_LEFT_HAND_LABEL_OFFSET))
#define item_notification_mode \
    QMAJIK_MENU_LIST_COUNT_NEAR(menu_display_data)

/* List the hands and the pack under a "Which one:" prompt and answer
   the pick. category_mask filters on the descriptor's category word
   (+0x1d), flag_mask on its flag word (+0x1f); a zero category mask
   passes everything. Hand entries carry their slot caption (the
   contexts at menu_display_data+114/118 are the right- and left-hand captions);
   pack items buried in a pile stay hidden. */
void far *notify_matching_items(owner, category_mask, flag_mask)
qmajik_actor far *owner;
register unsigned category_mask;
register unsigned flag_mask;
{
    qmajik_item_variant far *descriptor;
    qmajik_item_kind far *kind_entry;
    qmajik_item far *current;

    clear_item_notification_context();

    if (owner->equipment_slots != 0) {
        if (owner->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] != 0) {
            kind_entry =
                &itemnote_class_tables[
                     owner->equipment_slots[QMAJIK_RIGHT_HAND_SLOT]->item_class]
                     [owner->equipment_slots[QMAJIK_RIGHT_HAND_SLOT]->kind];
            descriptor =
                &kind_entry->variants[
                    owner->equipment_slots[QMAJIK_RIGHT_HAND_SLOT]->variant];
            if (((category_mask != 0 &&
                  (descriptor->categories & category_mask) != 0) ||
                 category_mask == 0))
                notify_item(owner->equipment_slots[QMAJIK_RIGHT_HAND_SLOT],
                            primary_item_context);

            if (flag_mask != 0 &&
                (descriptor->flags & flag_mask) != 0)
                notify_item(owner->equipment_slots[QMAJIK_RIGHT_HAND_SLOT],
                            primary_item_context);
        }

        if (owner->equipment_slots[QMAJIK_LEFT_HAND_SLOT] != 0) {
            kind_entry =
                &itemnote_class_tables[
                     owner->equipment_slots[QMAJIK_LEFT_HAND_SLOT]->item_class]
                     [owner->equipment_slots[QMAJIK_LEFT_HAND_SLOT]->kind];
            descriptor =
                &kind_entry->variants[
                    owner->equipment_slots[QMAJIK_LEFT_HAND_SLOT]->variant];
            if (((category_mask != 0 &&
                  (descriptor->categories & category_mask) != 0) ||
                 category_mask == 0) &&
                owner->equipment_slots[QMAJIK_LEFT_HAND_SLOT] !=
                    owner->equipment_slots[QMAJIK_SHIELD_ARM_SLOT] &&
                owner->equipment_slots[QMAJIK_LEFT_HAND_SLOT] !=
                    owner->equipment_slots[QMAJIK_RIGHT_HAND_SLOT])
                notify_item(owner->equipment_slots[QMAJIK_LEFT_HAND_SLOT],
                            secondary_item_context);

            if (flag_mask != 0 &&
                (descriptor->flags & flag_mask) != 0 &&
                owner->equipment_slots[QMAJIK_LEFT_HAND_SLOT] !=
                    owner->equipment_slots[QMAJIK_SHIELD_ARM_SLOT] &&
                owner->equipment_slots[QMAJIK_LEFT_HAND_SLOT] !=
                    owner->equipment_slots[QMAJIK_RIGHT_HAND_SLOT])
                notify_item(owner->equipment_slots[QMAJIK_LEFT_HAND_SLOT],
                            secondary_item_context);
        }
    }

    if (owner->inventory != 0) {
        current = owner->inventory;
        while (current != 0) {
            kind_entry =
                &itemnote_class_tables[current->item_class]
                     [current->kind];
            descriptor =
                &kind_entry->variants[current->variant];
            if ((((category_mask != 0 &&
                   (descriptor->categories & category_mask) != 0) ||
                  category_mask == 0)) &&
                (current->flags & QMAJIK_ITEM_IN_PILE) == 0)
                notify_item(current, 0);

            if (flag_mask != 0 &&
                (descriptor->flags & flag_mask) != 0 &&
                (current->flags & QMAJIK_ITEM_IN_PILE) == 0)
                notify_item(current, 0);

            while (current->next != 0 &&
                   (current->flags & QMAJIK_ITEM_CHAINED) != 0)
                current = current->next;
            if (current != 0)
                current = current->next;
        }
    }

    if (item_notification_mode == 0) {
        write_message_line(menu_no_item_notificatio_5537);
        return 0;
    }
    current = finish_item_notifications(menu_item_notification_message, 0);
    return current;
}

#undef itemnote_class_tables
/* ===== End inlined source: itemnote.c ===== */
#undef finish_item_notifications
#undef notify_item
#undef clear_item_notification_context
/* ===== Begin inlined source: handpick.c ===== */
#include "qapi.h"
#include "actors.h"
#include "menudata.h"
/* In-hand item selector recovered from MAJIK.EXE. */

extern unsigned char item_definition_data;
#define definition_groups \
    ((qmajik_item_kind far * far *)(&item_definition_data + QMAJIK_ITEM_CLASS_POINTER_TABLE_OFFSET))


/* Offer the items held in the hands, keeping only those whose descriptor
   categories overlap the mask (a zero mask passes everything). With one
   qualifying hand the item is returned outright; with two, both are
   listed under the "In hand:" prompt. */
void far *select_held_item_by_category(actor, mask)
qmajik_actor far *actor;
unsigned int mask;
{
    qmajik_item_variant far *descriptor;
    qmajik_item_kind far *kind_entry;

    clear_screen_entries();
    if (actor->equipment_slots != 0) {
        if (actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] != 0) {
            kind_entry = &definition_groups[
                actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT]->item_class]
                [actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT]->kind];
            descriptor = &kind_entry->variants[
                actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT]->variant];
            if ((mask != 0 &&
                 (descriptor->categories & mask) != 0) ||
                mask == 0) {
                if (actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] == 0 ||
                    actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] ==
                        actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT])
                    return actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT];
                add_text_list_entry(
                    actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT], 0);
            }
        }
        if (actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] != 0) {
            kind_entry = &definition_groups[
                actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT]->item_class]
                [actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT]->kind];
            descriptor = &kind_entry->variants[
                actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT]->variant];
            if ((mask != 0 &&
                 (descriptor->categories & mask) != 0) ||
                mask == 0) {
                if (actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] == 0 ||
                    actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] ==
                        actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT])
                    return actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT];
                add_text_list_entry(
                    actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT], 0);
            }
        }
    }
    return select_menu_list_record(menu_hand_prompt, 1);
}

#undef definition_groups
/* ===== End inlined source: handpick.c ===== */
#undef definition_groups
/* ===== Begin inlined source: zapcmd.c ===== */
#include "qapi.h"
#include "gstate.h"
#include "menudata.h"
/* Zap-item keyboard action recovered from MAJIK.EXE. */

#define zap_hero \
    shared_game_state.hero


#define zap_nothing \
    (*(char far * near *)((unsigned char near *)&menu_display_data + \
                         QMAJIK_ZAP_NOTHING_POINTER_OFFSET))
#define zap_blocked \
    (*(char far * near *)((unsigned char near *)&menu_display_data + \
                         QMAJIK_ZAP_BLOCKED_POINTER_OFFSET))

/* The z command selects a held wand, rejects confused or shop-restricted
   actors, consumes one charge, and runs the wand's zap-action chain. */
int zap_held_wand(qmajik_actor far *actor)
{
    qmajik_pool_record far *charges_effect;
    qmajik_item far *wand;

    if (actor == zap_hero &&
        (actor->modes & QMAJIK_CREATURE_SHOP_RESTRICTED) != 0) {
        write_message_line(zap_blocked);
        goto zap_cancelled;
    }
    if (find_record_by_kind(actor->effects, QMAJIK_EFFECT_CONFUSION) != 0) {
        write_message_line(menu_zap_confused);
        goto zap_cancelled;
    }
    if (actor->equipment_slots == 0)
        goto no_equipment_slots;
    clear_screen_entries();
    wand = select_held_item_by_category(actor, QMAJIK_CATEGORY_WAND);
    if (wand == 0) {
        write_message_line(zap_nothing);
        goto zap_cancelled;
    }
    charges_effect = find_record_by_kind(
        wand->effects, QMAJIK_EFFECT_ITEM_CHARGES);
    if (charges_effect == 0) {
        write_message_line(menu_zap_no_charges);
        goto zap_cancelled;
    }
    if (charges_effect->magnitude == 0) {
        write_message_line(menu_zap_empty);
        actor->stored_moves +=
            pace_after_effects(actor) / QMAJIK_EMPTY_WAND_PACE_DIVISOR +
            QMAJIK_MINIMUM_PACE;
    } else {
        run_tag_items(wand, QMAJIK_TAG_ZAP_ACTION);
        --charges_effect->magnitude;
        actor->stored_moves += pace_after_effects(actor);
    }
    return 1;

no_equipment_slots:
    write_message_line(menu_read_no_hands);

zap_cancelled:
    return 0;
}

#undef zap_hero
/* ===== End inlined source: zapcmd.c ===== */
/* ===== Begin inlined source: readcmd.c ===== */
#include "qapi.h"
#include "gstate.h"
#include "menudata.h"
/* Scroll-reading command. Recovered from MAJIK.EXE. */

extern char far shared_message_buffer[];
#define message_buffer shared_message_buffer

#define read_menu_list_count (*(int near *)((unsigned char near *)&menu_display_data + 3780))
#define read_blocked_message \
    (*(char far * near *)((unsigned char near *)&menu_display_data + 20))

/* R command: read a scroll (items passing the readable category mask). Blocked
   near the shopkeeper, when blind, in the dark, without hands, or while
   flying. A single scroll leaves play; a stack just loses one. */
int read_scroll(qmajik_actor far *actor)
{
    qmajik_item far *item;
    qmajik_pool_record far *quantity;

    if ((actor->modes & QMAJIK_CREATURE_SHOP_RESTRICTED) != 0) {
        write_message_line(read_blocked_message);
    } else if ((actor->modes & QMAJIK_CREATURE_CANNOT_SEE) != 0) {
        write_message_line(menu_read_blind);
    } else if (noticing_roll(actor->row, actor->column) <
               100 - effective_seeing(actor)) {
        write_message_line(menu_read_too_dark);
    } else if (actor->equipment_slots == 0) {
        write_message_line(menu_read_no_hands);
    } else if ((actor->modes & QMAJIK_CREATURE_FLYING) != 0) {
        write_message_line(menu_read_flying);
    } else {
        clear_screen_entries();
        item = notify_matching_items(actor, QMAJIK_CATEGORY_READABLE, 0);
        if (read_menu_list_count != 0) {
            if (item != 0) {
                strcpy(message_buffer, menu_read_prefix);
                strcat(message_buffer,
                            format_item_display_name(item));
                write_message_line(message_buffer);
                quantity = find_record_by_kind(
                    item->effects, QMAJIK_EFFECT_QUANTITY);
                if (quantity == 0 || quantity->magnitude == 1) {
                    if (actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] != item &&
                        actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] != item) {
                        /* Fumble roll: d100 against seven times the
                           effect-0x41e total over the second base stat. */
                        if (random_below(100) >
                            total_actor_effect(
                                actor, QMAJIK_TAG_DEXTERITY,
                                actor->stats->base_stats[QMAJIK_FUMBLE_BASE_STAT_INDEX]) * 7) {
                            write_message_line(menu_drop_twitch);
                            place_current_linked_target(actor);
                        }
                        unlink_actor_node(actor, item);
                    }
                    if (actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] == item)
                        actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] = 0;
                    if (actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] == item)
                        actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] = 0;
                    run_tag_items(item, QMAJIK_TAG_ON_READ);
                    release_item_chain(item);
                } else {
                    --quantity->magnitude;
                    item->row = actor->row;
                    item->column = actor->column;
                    run_tag_items(item, QMAJIK_TAG_ON_READ);
                }
                write_message_line(menu_read_disintegrates);
                actor->stored_moves += pace_after_effects(actor);
                return 1;
            }
            write_message_line(menu_read_nothing);
        }
    }
    return 0;
}

#undef message_buffer
/* ===== End inlined source: readcmd.c ===== */
/* ===== Begin inlined source: handslot.c ===== */
#include "qapi.h"
#include "actors.h"
#include "menus.h"
#include "menudata.h"
/* Equipment-slot selection helpers recovered from MAJIK.EXE. */

/* One row of the location table at menu_display_data+58: the slot a category bit
   claims first, and the route to try next when that slot is taken
   (rings cascade across the four fingers, wrist items to the other
   wrist); fallback 0 gives up. */
struct handslot_route {
    int slot;
    int fallback;
};

enum handslot_rule {
    HANDSLOT_ROUTE_COUNT = 10,
    HANDSLOT_NOT_FOUND = -1
};

#define handslot_enabled \
    (*(int near (*)[QMAJIK_EQUIPMENT_SLOT_COUNT])((unsigned char near *)&menu_display_data + 26))
#define handslot_suffixes \
    (*(char far * near (*)[QMAJIK_EQUIPMENT_SLOT_COUNT]) \
         ((unsigned char near *)&menu_display_data + \
          QMAJIK_MENU_RIGHT_HAND_LABEL_OFFSET))
#define handslot_routes \
    (*(struct handslot_route near (*)[HANDSLOT_ROUTE_COUNT])((unsigned char near *)&menu_display_data + 58))
#define menu_list_count QMAJIK_MENU_LIST_COUNT_NEAR(menu_display_data)

extern unsigned char item_definition_data;
#define definition_groups \
    ((qmajik_item_kind far * far *)(&item_definition_data + QMAJIK_ITEM_CLASS_POINTER_TABLE_OFFSET))


/* List the worn items in the enabled slots (the table at menu_display_data+26 marks
   belt, head, armor, and cloak -- the places a pin fastens to), each
   suffixed with its slot caption, and answer the picked slot's index,
   or -1 when nothing is chosen. */
int select_pin_anchor_slot(qmajik_actor far *actor)
{
    qmajik_item far *selected;
    qmajik_item far * far *slot;
    register int index;

    if (actor->equipment_slots != 0) {
        clear_screen_entries();
        slot = actor->equipment_slots;
        for (index = 0; index < QMAJIK_EQUIPMENT_SLOT_COUNT; ++index) {
            if (handslot_enabled[index] != 0) {
                selected = *slot;
                if (selected != 0)
                    add_text_list_entry(selected, handslot_suffixes[index]);
            }
            ++slot;
        }
        if (menu_list_count != 0) {
            selected = select_menu_list_record(menu_handslot_prompt, 1);
            if (selected != 0) {
                slot = actor->equipment_slots;
                for (index = 0; index < QMAJIK_EQUIPMENT_SLOT_COUNT; ++index) {
                    if (*slot == selected)
                        return index;
                    ++slot;
                }
            }
        }
    }
    return HANDSLOT_NOT_FOUND;
}

/* Find a free slot for the item: each of the low ten category bits of
   its descriptor names a wear location, and the route table walks from
   that location's first slot through its fallbacks. Answers the free
   slot, -1 when every candidate is taken, 0 when no bit matched. */
int find_free_equipment_slot(qmajik_actor far *actor,
                             qmajik_item far *item)
{
    qmajik_item far * far *slot;
    qmajik_item_variant far *descriptor;
    unsigned int locations;
    qmajik_item_kind far *kind_entry;
    register int index;
    register unsigned int bit;

    kind_entry = &definition_groups[item->item_class][item->kind];
    descriptor = &kind_entry->variants[item->variant];
    locations = descriptor->categories & QMAJIK_ITEM_LOCATION_MASK;
    bit = 1;
    index = 0;
    for (; index < HANDSLOT_ROUTE_COUNT; ++index) {
        if ((locations & bit) != 0) {
try_slot:
            slot = actor->equipment_slots;
            slot += handslot_routes[index].slot;
            if (*slot == 0)
                return handslot_routes[index].slot;
            if (handslot_routes[index].fallback == 0)
                return HANDSLOT_NOT_FOUND;
            index = handslot_routes[index].fallback;
            goto try_slot;
        }
        bit <<= 1;
    }
    return 0;
}

#undef menu_handslot_prompt
#undef handslot_routes
#undef handslot_suffixes
#undef handslot_enabled
#undef menu_list_count

#undef definition_groups
/* ===== End inlined source: handslot.c ===== */
#undef definition_groups
/* ===== Begin inlined source: wearcmd.c ===== */
#include "qapi.h"
#include "items.h"
#include "gstate.h"
#include "menus.h"
#include "menudata.h"
/* Equipment-wearing command. Recovered from MAJIK.EXE. */
/* W wear-equipment action recovered from MAJIK.EXE. */

/* 33-byte variant descriptor (catalog 7): the category word's low ten
   bits name wear locations; flag 0x4000 marks an item that fastens onto
   a worn one (a pin) instead of filling a slot. */
/* Eleven-byte kind entry from a class table (catalog 7). */
extern unsigned char item_definition_data;
extern char far shared_message_buffer[];
#define definition_groups \
    ((qmajik_item_kind far * far *)(&item_definition_data + QMAJIK_ITEM_CLASS_POINTER_TABLE_OFFSET))
#define message_buffer shared_message_buffer
#define menu_list_count QMAJIK_MENU_LIST_COUNT_NEAR(menu_display_data)
#define action_blocked_message \
    QMAJIK_MENU_ACTION_BLOCKED_NEAR(menu_display_data)
#define action_nothing_selected_message \
    QMAJIK_MENU_NOTHING_SELECTED_NEAR(menu_display_data)

#define wear_pack_suffix \
    (*(char far * near *)((unsigned char near *)&menu_display_data + 12))

/* W command: wear an item from the pack or a hand. A pin (descriptor
   flag 0x4000) is appended to the fastened chain of a worn item picked
   through select_pin_anchor_slot (at most eight links); anything else
   goes to the free slot its category bits name, and a shield-arm item
   (category bit 0x100) also displaces the left hand's load into the
   pack. Tag 0x3eb lets a held item refuse to leave the hand; 0x3ee runs
   its departure and kind 0x3e9 its on-wear effects. */
int wear_item(qmajik_actor far *actor)
{
    qmajik_item far *selected;
    qmajik_item far * far *equipment_cursor;
    qmajik_item far *chain_cursor;
    qmajik_item_variant far *descriptor;
    qmajik_item_kind far *kind_entry;
    register int index;

    if (actor == shared_game_state.hero &&
        (actor->modes & 4) != 0) {
        write_message_line(action_blocked_message);
        goto failed;
    }
    if (actor->inventory == 0) {
        write_message_line(menu_wear_no_pack);
        goto failed;
    }
    if ((actor->modes & QMAJIK_CREATURE_FLYING) != 0) {
        write_message_line(menu_wear_while_flying);
        goto failed;
    }

    clear_screen_entries();
    selected = notify_matching_items(
        actor, QMAJIK_ITEM_LOCATION_MASK, QMAJIK_CATEGORY_WEARABLE);
    if (menu_list_count == 0)
        goto failed;
    if (selected == 0) {
        write_message_line(action_nothing_selected_message);
        goto failed;
    }

    equipment_cursor = actor->equipment_slots;
    kind_entry = &definition_groups[selected->item_class][selected->kind];
    descriptor = &kind_entry->variants[selected->variant];
    if ((descriptor->flags & QMAJIK_DESCRIPTOR_FASTENS_TO_ITEM) == 0)
        goto regular_item;

    if ((index = select_pin_anchor_slot(actor)) < 0) {
        write_message_line(menu_wear_nothing_to_fast);
        goto failed;
    }
    equipment_cursor += index;
    chain_cursor = *equipment_cursor;
    for (index = 0; chain_cursor != 0; ++index)
        chain_cursor = chain_cursor->next;
    if (index > 7) {
        write_message_line(menu_wear_too_many_pins);
        goto failed;
    }

    if (actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] != selected &&
        actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] != selected) {
        /* Fumble roll: d100 against six times the effect-0x41e total
           over the second base stat. */
        if (random_below(100) >
            total_actor_effect(actor, QMAJIK_TAG_DEXTERITY,
                               actor->stats->base_stats[QMAJIK_FUMBLE_BASE_STAT_INDEX]) * 6) {
            write_message_line(menu_drop_twitch);
            place_current_linked_target(actor);
        }
        unlink_actor_node(actor, selected);
    } else {
        if (actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] == selected) {
            if (run_tag_items(selected, QMAJIK_TAG_FASTENED_ITEM) != 0)
                goto finished;
            actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] = 0;
        }
        if (actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] == selected) {
            if (run_tag_items(selected, QMAJIK_TAG_FASTENED_ITEM) != 0)
                goto finished;
            actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] = 0;
        }
    }
    run_tag_items(selected, QMAJIK_TAG_DEPARTURE);
    chain_cursor = *equipment_cursor;
    /* (flags | 1) is always non-zero, so this walks to the chain's last
       link -- kept as recovered. */
    while (chain_cursor->next != 0 &&
           (chain_cursor->flags | 1) != 0)
        chain_cursor = chain_cursor->next;
    chain_cursor->next = selected;
    selected->previous = chain_cursor;
    chain_cursor->flags |= 1;
    goto equipped;

regular_item:
    if ((index = find_free_equipment_slot(actor, selected)) < 0) {
        write_message_line(menu_wear_remove_first);
        goto failed;
    }
    goto regular_item_selected;

failed:
    return 0;

regular_item_selected:
    if (actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] != selected &&
        actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] != selected) {
        if (random_below(100) >
            total_actor_effect(actor, QMAJIK_TAG_DEXTERITY,
                               actor->stats->base_stats[QMAJIK_FUMBLE_BASE_STAT_INDEX]) * 6) {
            write_message_line(menu_drop_twitch);
            place_current_linked_target(actor);
        }
        unlink_actor_node(actor, selected);
    } else {
        if (actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] == selected) {
            if (run_tag_items(selected, QMAJIK_TAG_FASTENED_ITEM) != 0)
                goto finished;
            actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] = 0;
        }
        if (actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] == selected) {
            if (run_tag_items(selected, QMAJIK_TAG_FASTENED_ITEM) != 0)
                goto finished;
            actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] = 0;
        }
    }
    run_tag_items(selected, QMAJIK_TAG_DEPARTURE);

    if ((descriptor->categories & QMAJIK_CATEGORY_SHIELD_ARM) != 0) {
        if (actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] != 0) {
            if (run_tag_items(
                    actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT], QMAJIK_TAG_FASTENED_ITEM) == 0)
                goto replace_secondary;

finished:
            actor->stored_moves += pace_after_effects(actor);
            goto succeeded;

replace_secondary:
            if (insert_inventory_chain(
                    actor, actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT]) == 0) {
                strcpy(message_buffer, menu_pack_article);
                strcat(message_buffer,
                            format_item_display_name(
                                actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT]));
                strcat(message_buffer, wear_pack_suffix);
                write_message_line(message_buffer);
            }
            if (actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] ==
                actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT])
                actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] = 0;
        }
        actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] = selected;
    }
    equipment_cursor += index;
    *equipment_cursor = selected;

equipped:
    play_sound_effect(QMAJIK_SOUND_BURST_DESCENDING);
    strcpy(message_buffer, menu_wear_prefix);
    strcat(message_buffer, format_item_display_name(selected));
    write_message_line(message_buffer);
    walk_mutating_effects(selected, QMAJIK_TAG_ON_WEAR);
    actor->stored_moves += pace_after_effects(actor);
    check_gem_win_condition(actor, selected);

succeeded:
    return 1;
}

#undef menu_wear_prefix
#undef wear_pack_suffix
#undef menu_pack_article
#undef menu_drop_twitch
#undef menu_wear_remove_first
#undef menu_wear_too_many_pins
#undef menu_wear_nothing_to_fast
#undef menu_wear_while_flying
#undef menu_wear_no_pack
#undef action_nothing_selected_message
#undef action_blocked_message
#undef menu_list_count

#undef message_buffer
#undef definition_groups
#undef special_shared
/* ===== End inlined source: wearcmd.c ===== */
#undef definition_groups
#undef special_shared
/* ===== Begin inlined source: takeoff.c ===== */
#include "qapi.h"
#include "items.h"
#include "gstate.h"
#include "menus.h"
#include "menudata.h"
/* Equipment-removal command. Recovered from MAJIK.EXE. */
/* Uppercase-T take-off-equipment action recovered from MAJIK.EXE. */

/* 33-byte variant descriptor (catalog 7); flag 0x4000 at +0x1f marks an
   item that fastens onto a worn one instead of filling a slot. */
/* Eleven-byte kind entry from a class table (catalog 7). */

extern unsigned char item_definition_data;
extern char far shared_message_buffer[];
#define definition_groups \
    ((qmajik_item_kind far * far *)(&item_definition_data + QMAJIK_ITEM_CLASS_POINTER_TABLE_OFFSET))
#define message_buffer shared_message_buffer
#define menu_list_count QMAJIK_MENU_LIST_COUNT_NEAR(menu_display_data)
#define action_blocked_message \
    QMAJIK_MENU_ACTION_BLOCKED_NEAR(menu_display_data)
#define action_nothing_selected_message \
    QMAJIK_MENU_NOTHING_SELECTED_NEAR(menu_display_data)


/* T command: take a worn item off and put it in the pack. Items merely
   held in a hand are refused (P handles those); a kind-0x80 effect on the
   run is a welded curse; fastened items (descriptor flag 0x4000) unlink
   from their host chain, others clear every slot they fill. Tag 0x3ea
   asks permission, 0x3f0 runs the arrival back in the pack. */
int take_off_item(qmajik_actor far *actor)
{
    qmajik_item far *selected;
    qmajik_item far * far *equipment_cursor;
    qmajik_item far *chain_cursor;
    qmajik_item_variant far *descriptor;
    qmajik_item_kind far *kind_entry;
    register int index;

    if (actor == shared_game_state.hero &&
        (actor->modes & QMAJIK_CREATURE_ACTION_BLOCKED) != 0) {
        write_message_line(action_blocked_message);
        goto failed;
    }

    clear_screen_entries();
    draw_actor_inventory(actor, QMAJIK_ITEM_LOCATION_MASK);
    selected = select_menu_list_record(menu_takeoff_prompt, 1);
    if (menu_list_count == 0)
        goto failed;
    if (selected == 0) {
        write_message_line(action_nothing_selected_message);
        goto failed;
    }
    /* Held in the right hand, or in the left hand without being strapped
       to the shield arm: not worn, so not for this command. */
    if (actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] == selected ||
        (actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] == selected &&
         actor->equipment_slots[QMAJIK_SHIELD_ARM_SLOT] != selected)) {
        write_message_line(menu_takeoff_hands_first);
        goto failed;
    }
    goto selected_item;

failed:
    return 0;

selected_item:
    kind_entry = &definition_groups[selected->item_class][selected->kind];
    descriptor = &kind_entry->variants[selected->variant];
    chain_cursor = selected;
    chain_cursor->row = actor->row;
    chain_cursor->column = actor->column;
    if ((descriptor->flags & QMAJIK_DESCRIPTOR_FASTENS_TO_ITEM) == 0) {
        while (chain_cursor != 0) {
            chain_cursor->row = actor->row;
            chain_cursor->column = actor->column;
            if (find_record_by_kind(chain_cursor->effects,
                                    QMAJIK_EFFECT_CURSED_ITEM) != 0) {
                show_cursed_item_message(0, 0);
                goto finished;
            }
            if ((chain_cursor->flags & QMAJIK_RECORD_RUN_CONTINUES) != 0)
                chain_cursor = chain_cursor->next;
            else
                chain_cursor = 0;
        }
        if (run_tag_items(selected, QMAJIK_TAG_ON_TAKE_OFF) != 0)
            goto finished;
    }

    equipment_cursor = actor->equipment_slots;
    kind_entry = &definition_groups[selected->item_class][selected->kind];
    descriptor = &kind_entry->variants[selected->variant];
    if ((descriptor->flags & QMAJIK_DESCRIPTOR_FASTENS_TO_ITEM) != 0) {
        if (any_effect_handles(selected->effects, QMAJIK_TAG_ON_TAKE_OFF,
                               selected) != 0)
            goto finished;
        if ((selected->flags & QMAJIK_RECORD_RUN_CONTINUES) == 0)
            selected->previous->flags &= QMAJIK_CLEAR_WORD_BIT_0_MASK;
        selected->flags &= QMAJIK_CLEAR_WORD_BIT_0_MASK;
        selected->previous->next = selected->next;
        if (selected->next != 0)
            selected->next->previous = selected->previous;
        selected->next = 0;
        selected->previous = 0;
    } else {
        for (index = 0; index < QMAJIK_EQUIPMENT_SLOT_COUNT; ++index) {
            if (*equipment_cursor == selected)
                *equipment_cursor = 0;
            ++equipment_cursor;
        }
    }

    selected->row = actor->row;
    selected->column = actor->column;
    run_tag_items(selected, QMAJIK_TAG_ENTITY_ARRIVAL);
    insert_inventory_chain(actor, selected);
    play_sound_effect(QMAJIK_SOUND_BURST_DESCENDING);
    strcpy(message_buffer, menu_takeoff_prefix);
    strcat(message_buffer, format_item_display_name(selected));
    write_message_line(message_buffer);

finished:
    actor->stored_moves += pace_after_effects(actor);
    return 1;
}

#undef menu_takeoff_prefix
#undef menu_takeoff_hands_first
#undef menu_takeoff_prompt
#undef action_nothing_selected_message
#undef action_blocked_message
#undef menu_list_count

#undef message_buffer
#undef definition_groups
/* ===== End inlined source: takeoff.c ===== */
#undef special_shared
#undef definition_groups

#define node headed_node
/* ===== Begin inlined source: linkhead.c ===== */
#include "qapi.h"
#include "records.h"
#include "gstate.h"
/* Head-aware unlink object split from the recovered list-helper catch-all. */

/* The list head at DGROUP+0x13f (0x4_06AF) -- the catalog's "creatures
   alive" word is the head of this chain. */
#define node_head \
    (*(qmajik_link_node far * near *)(QMAJIK_GAME_DATA_BASE + QMAJIK_CREATURE_LIST_OFFSET))

/* Unlink a record from the doubly linked list whose head sits at
   DGROUP+0x13f, moving the head down when the record was first. */
int unlink_headed_node(qmajik_link_node far *record)
{
    if (record->previous != 0)
        record->previous->next = record->next;
    if (node_head == record)
        node_head = record->next;
    if (record->next != 0)
        record->next->previous = record->previous;
    record->previous = 0;
    record->next = 0;
    return 0;
}

#undef node_head
/* ===== End inlined source: linkhead.c ===== */
#undef node

/* ===== Begin inlined source: fastunlk.c ===== */
#include "qapi.h"
#include "items.h"
/* Unlink a complete run of fastened items from its containing list. */

/* Item record view (recomp/NAMING.md item family): the walk keys on the
   flag word at +0x10, whose 0x1 bit says the next item is fastened on. */
/* Unlink an item together with its whole fastened run (the flag-0x1
   chain) from the list it sits in; the run itself stays connected. */
int unlink_fastened_item_run(qmajik_item far *first_item)
{
    qmajik_item far *last_item;

    last_item = first_item;
    while (last_item != 0) {
        if ((last_item->flags & QMAJIK_ITEM_CHAINED) == 0)
            break;
        last_item = last_item->next;
    }
    if (first_item->previous != 0)
        first_item->previous->next = last_item->next;
    if (last_item->next != 0)
        last_item->next->previous = first_item->previous;
    first_item->previous = 0;
    last_item->next = 0;
    return 0;
}
/* ===== End inlined source: fastunlk.c ===== */

#define node plain_node
/* ===== Begin inlined source: linkunlk.c ===== */
#include "qapi.h"
#include "records.h"
/* Plain unlink object split from the recovered list-helper catch-all. */

/* Unlink a record from its doubly linked list and clear both links. */
int unlink_node(qmajik_link_node far *record)
{
    if (record->previous != 0)
        record->previous->next = record->next;
    if (record->next != 0)
        record->next->previous = record->previous;
    record->previous = 0;
    record->next = 0;
    return 0;
}
/* ===== End inlined source: linkunlk.c ===== */
#undef node

/* ===== Begin inlined source: unlactor.c ===== */
#include "qapi.h"
#include "unlinkdf.h"

/* Unlink an item (and the pile chained under it) from a creature's
   pack: stamp each lifted record with the creature's square, run the
   item's kind-0x3f0 chained action, and follow the pile by the low
   chain bit -- or by the 0x10 in-pile bit when the item's descriptor
   sets flag 0x8000. */
int unlink_actor_node(qmajik_actor far *owner,
                      unlink_item far *node)
{
    unlink_item far *current;
    qmajik_item_variant far *subdefinition;
    qmajik_item_kind far *definition;

    if (node != 0) {
        current = owner->inventory;
        while (current != 0 && current != node)
            current = current->next;

        if (current != 0) {
            current->row = owner->row;
            current->column = owner->column;
            run_tag_items(node, QMAJIK_TAG_ENTITY_ARRIVAL);

            definition =
                &unlink_definition_groups[node->item_class][node->kind];
            subdefinition = &definition->variants[node->variant];
            if ((subdefinition->flags & QMAJIK_DESCRIPTOR_EFFECTS_STOP) != 0) {
                while (current->next != 0) {
                    if ((current->next->flags & QMAJIK_ITEM_IN_PILE) == 0)
                        break;
                    do {
                        current = current->next;
                        current->row = owner->row;
                        current->column = owner->column;
                    } while ((current->flags & 1) != 0);
                }
            } else {
                while ((current->flags & 1) != 0) {
                    current = current->next;
                    current->row = owner->row;
                    current->column = owner->column;
                }
            }

            if (owner->inventory == node)
                owner->inventory = current->next;
            if (node->previous != 0)
                node->previous->next = current->next;
            if (current->next != 0)
                current->next->previous = node->previous;
            current->next = 0;
            node->previous = 0;
    return 0;
}

#undef unlink_definition_groups
    }
    return 1;
}
/* ===== End inlined source: unlactor.c ===== */
/* ===== Begin inlined source: packlist.c ===== */
#include "qapi.h"
#include "actors.h"
#include "menus.h"
#include "menudata.h"
/* Pack-list command. Recovered from MAJIK.EXE. */

/*
 * Partial view of an item record (recomp/NAMING.md item family): the walk
 * only reads the forward link and the flag word at +0x10.
 */
typedef qmajik_item action_i_item;

union action_i_item_pointer {
    long far_address;
    action_i_item far *pointer;
    struct {
        unsigned int offset;
        unsigned int segment;
    } words;
};

typedef qmajik_actor action_i_actor;

#define menu_list_count QMAJIK_MENU_LIST_COUNT_NEAR(menu_display_data)



/* i command: list the pack -- items buried in a pile (flag 0x10) are left
   out and each fastened run (flag 0x1 chains) counts as one entry -- then
   offer the pick menu. */
int list_pack(action_i_actor far *actor)
{
    union action_i_item_pointer item;

    if ((item.far_address = *(long far *)&actor->inventory) == 0L)
        goto empty_pack;
    clear_screen_entries();
    while (item.pointer != 0) {
        if ((item.pointer->flags & QMAJIK_ITEM_IN_PILE) == 0)
            add_text_list_entry(item.pointer, 0);
        while (item.pointer->next != 0 &&
               (item.pointer->flags & 1) != 0)
            item.pointer = item.pointer->next;
        if (item.pointer != 0)
            item.pointer = item.pointer->next;
    }
    if (menu_list_count != 0)
        goto select_item;

empty_pack:
    write_message_line(menu_action_i_empty_pack);
    goto done;

select_item:
    item.pointer = select_menu_list_record(menu_action_i_pack_prompt, 1);

done:
    return 0;
}

#undef menu_action_i_pack_prompt
#undef menu_action_i_empty_pack
#undef menu_list_count
/* ===== End inlined source: packlist.c ===== */
/* ===== Begin inlined source: packitem.c ===== */
#include "qapi.h"
#include "actors.h"
#include "menudata.h"
/* Move a held item into the pack. Recovered from MAJIK.EXE. */

extern char far shared_message_buffer[];
#define message_buffer shared_message_buffer

#define pack_suffix (*(char far * near *)((unsigned char near *)&menu_display_data + 12))
#define pack_nothing (*(char far * near *)((unsigned char near *)&menu_display_data + 16))

/* P command: move an item held in a hand into the pack. A strapped item
   filling the left-hand and shield-arm slots must be taken off instead;
   QMAJIK_TAG_FASTENED_ITEM lets its chain veto leaving the hand. */
int stow_held_item(qmajik_actor far *actor)
{
    qmajik_item far *selected;
    qmajik_item far * far *equipment_slots;

    if (actor->equipment_slots == 0) {
        write_message_line(menu_pack_no_hands);
        return 0;
    }

    selected = select_held_item_by_category(actor, 0);
    if (selected == 0) {
        write_message_line(pack_nothing);
        return 0;
    }

    equipment_slots = actor->equipment_slots;
    if (equipment_slots[QMAJIK_LEFT_HAND_SLOT] == selected &&
        equipment_slots[QMAJIK_SHIELD_ARM_SLOT] == selected) {
        strcpy(message_buffer, menu_drop_remove_first);
        strcat(message_buffer, format_item_display_name(selected));
        strcat(message_buffer, menu_drop_remove_suffix);
        write_message_line(message_buffer);
        return 0;
    }

    if (equipment_slots[QMAJIK_RIGHT_HAND_SLOT] == selected) {
        if (run_tag_items(equipment_slots[QMAJIK_RIGHT_HAND_SLOT],
                          QMAJIK_TAG_FASTENED_ITEM) != 0)
            return 1;
        insert_inventory_chain(actor, selected);
        equipment_slots[QMAJIK_RIGHT_HAND_SLOT] = 0;
        if (equipment_slots[QMAJIK_LEFT_HAND_SLOT] == selected)
            equipment_slots[QMAJIK_LEFT_HAND_SLOT] = 0;
    }

    if (equipment_slots[QMAJIK_LEFT_HAND_SLOT] == selected) {
        if (run_tag_items(equipment_slots[QMAJIK_LEFT_HAND_SLOT],
                          QMAJIK_TAG_FASTENED_ITEM) != 0)
            return 1;
        insert_inventory_chain(actor, selected);
        equipment_slots[QMAJIK_LEFT_HAND_SLOT] = 0;
    }

    strcpy(message_buffer, menu_pack_article);
    strcat(message_buffer, format_item_display_name(selected));
    strcat(message_buffer, pack_suffix);
    write_message_line(message_buffer);
    play_sound_effect(QMAJIK_SOUND_BURST_DESCENDING);
    actor->stored_moves += pace_after_effects(actor);
    return 1;
}

#undef message_buffer
/* ===== End inlined source: packitem.c ===== */
/* ===== Begin inlined source: receq.c ===== */
#include "qapi.h"
/* Record and effect-chain equality test recovered from MAJIK.EXE. */

#include "items.h"


/* Decide whether two items may NOT stack: 1 when they differ, 0 when
   they match. They must agree on appearance, class, variant, flag word,
   and kind, and every effect of the first (kind-10 quantities aside)
   must find a same-kind effect on the second agreeing in handler,
   flags, tag, and strength -- an enchantment (kind 4) must match its
   magnitude too. invadd.c calls this through inventory_items_match. */
int items_do_not_stack(qmajik_item far *candidate,
                       qmajik_item far *existing)
{
    qmajik_pool_record far *effect;
    qmajik_pool_record far *matching;

    if (candidate->appearance == existing->appearance &&
        candidate->item_class == existing->item_class &&
        candidate->variant == existing->variant &&
        candidate->flags == existing->flags &&
        candidate->kind == existing->kind) {
        effect = candidate->effects;
        while (effect != 0) {
            if (effect->kind != QMAJIK_EFFECT_QUANTITY) {
                matching = find_record_by_kind(existing->effects, effect->kind);
                if (matching == 0 ||
                    effect->handler != matching->handler ||
                    effect->flags != matching->flags ||
                    effect->tag != matching->tag ||
                    effect->strength != matching->strength ||
                    (effect->kind == QMAJIK_EFFECT_ENCHANTMENT &&
                     effect->magnitude != matching->magnitude))
                    return 1;
            }
            if (effect != 0)
                effect = effect->next;
        }
        return 0;
    }
    return 1;
}
/* ===== End inlined source: receq.c ===== */
#define inventory_items_match items_do_not_stack
/* ===== Begin inlined source: invadd.c ===== */
#include "qapi.h"
#include "actors.h"
#include "menudata.h"
/* Inventory-chain insertion and merge recovered from MAJIK.EXE. */

enum inventory_insert_rule {
    INVENTORY_INITIAL_STACK_QUANTITY = 2,
    INVENTORY_IMPLICIT_ITEM_QUANTITY = 1,
    INVENTORY_MAXIMUM_CHAIN_INDEX = 49
};

/* QMAJIK_DESCRIPTOR_STACKS lets matching items merge into one stack. */
/* Eleven-byte kind entry from a class table (catalog 7). */
extern unsigned char item_definition_data;
#define inv_variant_groups \
    ((qmajik_item_kind far * far *)(&item_definition_data + QMAJIK_ITEM_CLASS_POINTER_TABLE_OFFSET))


/* Put an item (with everything fastened to it) into the actor's pack.
   A stackable item merges into a matching stack's quantity effect;
   past the maximum pack index the item falls to the floor with an
   overflow message. Once packed, light and darkness effects are
   stripped. The departure tag runs when ownership changes. */
int insert_inventory_chain(actor, item)
qmajik_actor far *actor;
qmajik_item far *item;
{
    qmajik_item far *tail;
    qmajik_item far *scan;
    qmajik_pool_record far *existing_quantity;
    qmajik_pool_record far *source_quantity;
    qmajik_item_variant far *descriptor;
    qmajik_item_kind far *kind_entry;
    register int count;

    item->row = actor->row;
    item->column = actor->column;
    tail = item;
    while (tail->next != 0)
        tail = tail->next;

    kind_entry = inv_variant_groups[item->item_class] + item->kind;
    descriptor = kind_entry->variants + item->variant;
    if ((descriptor->flags & QMAJIK_DESCRIPTOR_STACKS) != 0) {
        scan = actor->inventory;
        while (scan != 0) {
            if (inventory_items_match(item, scan) != 0) {
                while (scan != 0 &&
                       (scan->flags & QMAJIK_ITEM_CHAINED) != 0)
                    scan = scan->next;
                if (scan != 0)
                    scan = scan->next;
            }
            else {
                if ((existing_quantity = find_record_by_kind(
                         scan->effects, QMAJIK_EFFECT_QUANTITY)) == 0) {
                    if ((source_quantity = find_record_by_kind(
                             item->effects, QMAJIK_EFFECT_QUANTITY)) == 0)
                        existing_quantity = attach_item_effect(
                            scan, QMAJIK_EFFECT_QUANTITY, 0,
                            INVENTORY_INITIAL_STACK_QUANTITY, 0, 0);
                    else
                        existing_quantity = attach_item_effect(
                            scan, QMAJIK_EFFECT_QUANTITY, 0,
                            source_quantity->magnitude +
                                INVENTORY_IMPLICIT_ITEM_QUANTITY,
                            0, 0);
                }
                else {
                    if ((source_quantity = find_record_by_kind(
                             item->effects, QMAJIK_EFFECT_QUANTITY)) == 0)
                        existing_quantity->magnitude++;
                    else
                        existing_quantity->magnitude +=
                            source_quantity->magnitude;
                }
                release_item_chain(item);
                goto inventory_finished;
            }
        }
    }

    count = 0;
    scan = actor->inventory;
    while (scan != 0) {
        if (count > INVENTORY_MAXIMUM_CHAIN_INDEX) {
            write_message_line(menu_inventory_overflow__6126);
            run_tag_items(item, QMAJIK_TAG_DEPARTURE);
            add_object_chain_to_cell(actor->row, actor->column, item);
            return 1;
        }
        while ((scan->flags & QMAJIK_ITEM_CHAINED) != 0 ||
               (scan->flags & QMAJIK_ITEM_IN_PILE) != 0) {
            scan = scan->next;
            if (scan == 0)
                break;
        }
        count++;
        if (scan != 0)
            scan = scan->next;
    }

    if (actor->inventory != 0) {
        actor->inventory->previous = tail;
        tail->next = actor->inventory;
    }
    run_tag_items(item, QMAJIK_TAG_DEPARTURE);
    actor->inventory = item;
    item->row = 0;
    item->column = 0;
    for (;;) {
        if ((existing_quantity = find_record_by_kind(
                 item->effects, QMAJIK_ITEM_LIGHT_EFFECT)) == 0) {
            if ((existing_quantity = find_record_by_kind(
                     item->effects, QMAJIK_ITEM_DARKNESS_EFFECT)) == 0)
                goto inventory_finished;
        }
        detach_and_free_object_run(item, existing_quantity);
    }

inventory_finished:
    return 0;
}

#undef inv_variant_groups
/* ===== End inlined source: invadd.c ===== */
#undef inventory_items_match
/* ===== Begin inlined source: packpick.c ===== */
#include "qapi.h"
#include "actors.h"
#include "menudata.h"
/* Build and present a filtered carried-inventory menu. */

extern unsigned char item_definition_data;
#define pack_definition_groups \
    ((qmajik_item_kind far * far *) \
         (&item_definition_data + QMAJIK_ITEM_CLASS_POINTER_TABLE_OFFSET))

/* List the pack under an "In pack" prompt and let the player pick one.
   With a non-zero filter only items whose descriptor categories overlap
   it are shown; buried items (flag 0x10) stay hidden and each fastened
   run (flag 0x1 chains) counts as one entry. */
void far *select_filtered_pack_item(qmajik_actor far *owner,
                                    register int category_filter)
{
    qmajik_item_variant far *descriptor;
    qmajik_item_kind far *kind_entry;
    qmajik_item far *object;

    clear_screen_entries();
    if (owner->inventory != 0) {
        object = owner->inventory;
        while (object != 0) {
            kind_entry = &pack_definition_groups[object->item_class]
                             [object->kind];
            descriptor = &kind_entry->variants[object->variant];
            if (category_filter != 0) {
                if ((descriptor->categories & category_filter) != 0)
                    goto include_object;
            }
            if (category_filter != 0)
                goto skip_object;
include_object:
            if ((object->flags & QMAJIK_ITEM_IN_PILE) == 0)
                add_text_list_entry(object, 0);
skip_object:
            while (object != 0 &&
                   (object->flags & QMAJIK_ITEM_CHAINED) != 0)
                object = object->next;
            if (object != 0)
                object = object->next;
        }
    }
    return select_menu_list_record(
        menu_text_in_pack,
        QMAJIK_MENU_REQUIRES_SELECTION);
}

#undef pack_definition_groups
/* ===== End inlined source: packpick.c ===== */
/* ===== Begin inlined source: cloneobj.c ===== */
#include "qapi.h"
#include "items.h"
/* Linked object-record cloning recovered from MAJIK.EXE. */


/* Duplicate an item record and its whole effect chain. Every item field
   is copied; the copied effects are prepended one by one, so the clone's
   chain comes out in reverse order. The clone starts unlinked. */
void far *clone_object_record(source)
qmajik_item far *source;
{
    qmajik_item far *copy;
    qmajik_pool_record far *source_detail;
    qmajik_pool_record far *copy_detail;

    copy = allocate_item_record();
    copy->next = 0;
    copy->previous = 0;
    copy->level = source->level;
    copy->quality = source->quality;
    copy->appearance = source->appearance;
    copy->grade = source->grade;
    copy->row = source->row;
    copy->column = source->column;
    copy->variant = source->variant;
    copy->flags = source->flags;
    copy->kind = source->kind;
    copy->item_class = source->item_class;

    source_detail = source->effects;
    while (source_detail != 0) {
        copy_detail = allocate_pool_record();
        copy_detail->next = copy->effects;
        if (copy->effects != 0)
            copy_detail->next->previous = copy_detail;
        copy->effects = copy_detail;
        copy_detail->previous = 0;
        copy_detail->kind = source_detail->kind;
        copy_detail->handler = source_detail->handler;
        copy_detail->flags = source_detail->flags;
        copy_detail->tag = source_detail->tag;
        copy_detail->strength = source_detail->strength;
        copy_detail->magnitude = source_detail->magnitude;
        source_detail = source_detail->next;
    }
    return copy;
}
/* ===== End inlined source: cloneobj.c ===== */
/* ===== Begin inlined source: targdisp.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Dispatch an effect to the creature or floor item at its encoded target. */

/* One eight-byte grid entry (recomp/NAMING.md grid entry). */
typedef qmajik_index_cell target_grid_cell;
typedef qmajik_index_cell target_grid_row[QMAJIK_MAP_COLUMNS];

/* Contextual name for a canonical effect whose magnitude packs a square. */
typedef qmajik_effect_record encoded_target_effect;

/* Opaque families: this dispatcher passes the pointers without reading them. */
typedef struct target_creature target_creature;
typedef struct target_floor_item target_floor_item;

extern unsigned char floor_list_table;
#define target_map_cells \
    (*(target_grid_row far * far *) \
         (QMAJIK_GAME_DATA_BASE + QMAJIK_GRID_POINTER_OFFSET))
#define target_actor_table \
    (*(target_creature far * far * far *) \
         (&floor_list_table + 4U))
#define target_object_table \
    (*(target_floor_item far * far * far *) \
         &floor_list_table)

/* Deliver a record's effect at the square its magnitude word names:
   a creature standing there takes the impact; failing that, whatever
   lies on the floor list gets the mode-four action. */
int apply_record_at_encoded_position(
    void far *record, encoded_target_effect far *target_effect)
{
    target_creature far *creature;
    target_floor_item far *floor_item;

    if ((creature = target_actor_table[
             target_map_cells[
                 QMAJIK_EFFECT_UNSIGNED_MAGNITUDE(target_effect) &
                     QMAJIK_POSITION_ROW_MASK]
                             [(QMAJIK_EFFECT_UNSIGNED_MAGNITUDE(target_effect) &
                               QMAJIK_POSITION_COLUMN_MASK) >>
                              QMAJIK_POSITION_COLUMN_SHIFT]
                                 .creature]) != 0) {
        resolve_item_impact(creature, record);
    } else {
        if ((floor_item = target_object_table[
                 target_map_cells[
                     QMAJIK_EFFECT_UNSIGNED_MAGNITUDE(target_effect) &
                     QMAJIK_POSITION_ROW_MASK]
                                 [(QMAJIK_EFFECT_UNSIGNED_MAGNITUDE(target_effect) &
                                   QMAJIK_POSITION_COLUMN_MASK) >>
                                  QMAJIK_POSITION_COLUMN_SHIFT]
                                     .floor_list]) != 0)
            apply_mode_four_action(record, floor_item);
    }
    return 0;
}

#undef target_object_table
#undef target_actor_table
#undef target_map_cells
/* ===== End inlined source: targdisp.c ===== */
/* ===== Begin inlined source: invtotal.c ===== */
#include "qapi.h"
#include "actors.h"
/* Actor inventory-value accumulation recovered from MAJIK.EXE. */

/* Contextual name for the canonical quantity effect. */
typedef qmajik_effect_record quantity_record;


/* Total the load the actor carries: each item counts its grade byte
   times its kind-10 quantity (1 without one), over every equipment slot
   and the pack, seeded by the inventory-value effect total. An item filling two
   hand slots -- or the left hand and the shield arm -- counts once.
   step.c weighs this against the carry limit. */
int actor_weight(qmajik_actor far *actor)
{
    qmajik_item far *item;
    qmajik_item far * far *slot;
    quantity_record far *quantity;
    int index;
    register int item_value;
    register int total;

    total = 0;
    total = total_actor_effect(actor, QMAJIK_TAG_INVENTORY_VALUE, total);
    if (actor->equipment_slots != 0) {
        slot = actor->equipment_slots;
        for (index = 0; index < QMAJIK_EQUIPMENT_SLOT_COUNT; ++index) {
            item = *slot;
            while (item != 0) {
                if (item != 0 && index == QMAJIK_LEFT_HAND_SLOT &&
                    actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] == item)
                    break;
                if (item != 0 && index == QMAJIK_SHIELD_ARM_SLOT &&
                    actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] == item)
                    break;
                item_value = item->grade;
                quantity = find_record_by_kind(
                    item->effects, QMAJIK_EFFECT_QUANTITY);
                if (quantity != 0)
                    item_value = quantity->magnitude * item_value;
                total += item_value;
                item = item->next;
            }
            ++slot;
        }
    }

    item = actor->inventory;
    while (item != 0) {
        item_value = item->grade;
        quantity = find_record_by_kind(
            item->effects, QMAJIK_EFFECT_QUANTITY);
        if (quantity != 0)
            item_value = quantity->magnitude * item_value;
        total += item_value;
        item = item->next;
    }
    return total;
}
/* ===== End inlined source: invtotal.c ===== */
/* ===== Begin inlined source: dropcmd.c ===== */
#include "qapi.h"
#include "items.h"
#include "gstate.h"
#include "menudata.h"
/* Item-drop command. Recovered from MAJIK.EXE. */
/* D drop-item action recovered from MAJIK.EXE. */

/* 33-byte variant descriptor (catalog 7): only the flag word at +0x1f
   is read here. */
/* Eleven-byte kind entry from a class table (catalog 7). */
extern unsigned char item_definition_data;
extern unsigned char floor_list_table;
extern char far shared_message_buffer[];
#define definition_groups \
    ((qmajik_item_kind far * far *)(&item_definition_data + QMAJIK_ITEM_CLASS_POINTER_TABLE_OFFSET))
#define special_object_lists \
    (*(qmajik_item far * far * near *)&floor_list_table)
#define message_buffer shared_message_buffer



/* d command: pick an item, ask how many when it is a stack, offer any
   container on the square (an item whose descriptor carries flag 0x8000
   and whose chain holds a container effect), then drop the item -- or the
   split-off part of the stack -- into the container or onto the floor. */
int drop_item(qmajik_actor far *actor)
{
    qmajik_item far *selected;
    qmajik_item far *ground_item;
    qmajik_item far *copy;
    qmajik_item_variant far *descriptor;
    qmajik_item_kind far *kind_entry;
    int use_container;
    qmajik_pool_record far *quantity;
    char input[8];
    register int amount;
    register int key;

    if (actor->equipment_slots == 0) {
        write_message_line(menu_drop_no_hands);
        goto failed;
    }
    clear_screen_entries();
    selected = notify_matching_items(actor, 0, 0);
    if (selected == 0)
        goto nothing_dropped;

    /* An item filling both the left hand and the shield arm is strapped
       on and must be taken off first. */
    if (actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] == selected &&
        actor->equipment_slots[QMAJIK_SHIELD_ARM_SLOT] == selected) {
        strcpy(message_buffer, menu_drop_remove_first);
        strcat(message_buffer, format_item_display_name(selected));
        strcat(message_buffer, menu_drop_remove_suffix);
        write_message_line(message_buffer);
        goto failed;
    }

    amount = 1;
    if ((quantity = find_record_by_kind(
             selected->effects, QMAJIK_EFFECT_QUANTITY)) != 0 &&
        quantity->magnitude > 1) {
        write_message_line(format_item_display_name(selected));
        sprintf(message_buffer, menu_drop_amount_prompt,
                       quantity->magnitude);
        write_message_line(message_buffer);
        read_text_input(input);
        amount = atol(input);
        if (amount == 0)
            goto nothing_dropped;
    }

    use_container = 0;
    ground_item = special_object_lists[
        shared_game_state.grid[actor->row][actor->column].floor_list];
    goto scan_condition;

scan_body:
    kind_entry = &definition_groups[ground_item->item_class]
                                   [ground_item->kind];
    descriptor = &kind_entry->variants[ground_item->variant];
    if ((descriptor->flags & QMAJIK_DESCRIPTOR_EFFECTS_STOP) == 0)
        goto advance_noncontainer;
    if (find_record_by_kind(
            ground_item->effects, QMAJIK_EFFECT_CONTAINER) == 0)
        goto advance_one;

    strcpy(message_buffer, menu_drop_container_prefix);
    strcat(message_buffer, format_item_display_name(ground_item));
    strcat(message_buffer, menu_drop_container_suffix);
    key = 0;
    while (key != QMAJIK_KEY_ESCAPE && key != 'n' && key != 'y') {
        write_message_line(message_buffer);
        key = read_key_code();
    }
    if (key != QMAJIK_KEY_ESCAPE)
        goto key_not_escape;

nothing_dropped:
    write_message_line(menu_drop_nothing);

failed:
    return 0;

key_not_escape:
    if (key == 'y') {
        use_container = 1;
        goto scan_done;
    }
    goto advance_one;

check_container_chain:
    if ((ground_item->flags & QMAJIK_ITEM_IN_PILE) == 0)
        goto scan_condition;
    goto advance_attached_condition;

advance_attached_body:
    ground_item = ground_item->next;

advance_attached_condition:
    if ((ground_item->flags & 1) != 0)
        goto advance_attached_body;
    if (ground_item == 0)
        goto after_advance_one;

advance_one:
    ground_item = ground_item->next;

after_advance_one:
    if (ground_item != 0)
        goto check_container_chain;
    goto scan_condition;

advance_noncontainer_body:
    ground_item = ground_item->next;

advance_noncontainer:
    if ((ground_item->flags & 1) != 0)
        goto advance_noncontainer_body;
    if (ground_item != 0)
        ground_item = ground_item->next;

scan_condition:
    if (ground_item != 0)
        goto scan_body;

scan_done:
    if (actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] == selected ||
        actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] == selected)
        goto held_item;

    /* Fumble roll for items pulled out of the pack: d100 against six
       times the effect-0x41e total over the second base stat. */
    if (random_below(100) >
        total_actor_effect(actor, QMAJIK_TAG_DEXTERITY,
                           actor->stats->base_stats[QMAJIK_FUMBLE_BASE_STAT_INDEX]) * 6) {
        write_message_line(menu_drop_twitch);
        place_current_linked_target(actor);
    }
    if (quantity != 0 && quantity->magnitude > amount) {
        copy = clone_object_record(selected);
        copy->row = actor->row;
        copy->column = actor->column;
        run_tag_items(copy, QMAJIK_TAG_ENTITY_ARRIVAL);
        quantity->magnitude -= amount;
        if ((quantity = find_record_by_kind(
                 copy->effects, QMAJIK_EFFECT_QUANTITY)) != 0) {
            if (amount > 1)
                quantity->magnitude = amount;
            else
                detach_and_free_object_run(copy, quantity);
        }
        selected = copy;
        goto place_result;
    }
    unlink_actor_node(actor, selected);
    goto detach_complete;

held_item:
    /* Tag 0x3eb asks the held item's chain whether it may leave the
       hand; a non-zero answer refuses (the turn is still spent). */
    if (run_tag_items(selected, QMAJIK_TAG_FASTENED_ITEM) != 0)
        goto succeeded;
    if (quantity != 0 && quantity->magnitude > amount) {
        copy = clone_object_record(selected);
        copy->row = actor->row;
        copy->column = actor->column;
        quantity->magnitude -= amount;
        if ((quantity = find_record_by_kind(
                 copy->effects, QMAJIK_EFFECT_QUANTITY)) != 0) {
            if (amount > 1)
                quantity->magnitude = amount;
            else
                detach_and_free_object_run(copy, quantity);
        }
        selected = copy;
        goto detach_complete;
    }
    if (actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] == selected)
        actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] = 0;
    if (actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] == selected)
        actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] = 0;

detach_complete:
    /* Tag 0x3ee runs the departure handlers (counterpart of the 0x3f0
       an arrival runs). */
    run_tag_items(selected, QMAJIK_TAG_DEPARTURE);

place_result:
    if (use_container != 0) {
        copy = selected;
        while (copy->next != 0)
            copy = copy->next;
        copy->next = ground_item->next;
        selected->flags |= QMAJIK_ITEM_IN_PILE;
        if (ground_item->next != 0)
            ground_item->next->previous = selected;
        ground_item->next = selected;
        selected->previous = ground_item;
        strcpy(message_buffer, menu_drop_put_prefix);
        strcat(message_buffer, format_item_display_name(selected));
        strcat(message_buffer, menu_drop_container_join);
        strcat(message_buffer,
                    format_item_display_name(ground_item));
    } else {
        place_on_map(actor->row, actor->column, selected);
        strcpy(message_buffer, menu_drop_prefix);
        strcat(message_buffer, format_item_display_name(selected));
    }
    play_sound_effect(QMAJIK_SOUND_BURST_DESCENDING);
    write_message_line(message_buffer);

succeeded:
    actor->stored_moves += pace_after_effects(actor);
    return 1;
}

#undef message_buffer
#undef special_object_lists
#undef definition_groups
#undef special_shared
/* ===== End inlined source: dropcmd.c ===== */
#undef definition_groups
#undef special_shared
#define item_descriptor drawn_item_descriptor
#define draw_inventory_item add_text_list_entry
/* ===== Begin inlined source: invdraw.c ===== */
#include "qapi.h"
#include "actors.h"
#include "menus.h"
#include "menudata.h"
/* Actor inventory-slot drawing recovered from MAJIK.EXE. */

extern unsigned char item_definition_data;
#define item_type_groups \
    ((qmajik_item_kind far * far *)(&item_definition_data + QMAJIK_ITEM_CLASS_POINTER_TABLE_OFFSET))

#define inventory_slot_positions \
    (*(void far * near (*)[QMAJIK_EQUIPMENT_SLOT_COUNT]) \
         ((unsigned char near *)&menu_display_data + \
          QMAJIK_MENU_RIGHT_HAND_LABEL_OFFSET))

/* List the sixteen equipment slots, each entry suffixed with its slot
   caption (right hand ... cloak, at menu_display_data+114); a non-zero mask keeps
   only items whose descriptor categories overlap it. Items fastened
   onto a slot's item follow with a " pin" suffix when their descriptor
   carries flag 0x4000. */
int draw_actor_inventory(qmajik_actor far *actor,
                         unsigned int display_mask)
{
    qmajik_item far *item;
    qmajik_item far * far *slot;
    qmajik_item far *nested;
    qmajik_item_variant far *descriptor;
    qmajik_item_kind far *kind_entry;
    register int index;
    register unsigned int mask;

    mask = display_mask;
    if (actor->equipment_slots != 0) {
        slot = actor->equipment_slots;
        for (index = 0; index < QMAJIK_EQUIPMENT_SLOT_COUNT; ++index) {
            item = *slot;
            if (item != 0) {
                kind_entry = item_type_groups[item->item_class] + item->kind;
                descriptor = kind_entry->variants + item->variant;
                if ((mask != 0 &&
                     (descriptor->categories & mask) != 0) ||
                    mask == 0)
                    draw_inventory_item(item,
                                        inventory_slot_positions[index]);

                /* This OR is always non-zero, but preserves recovered flow. */
                if ((item->flags | QMAJIK_ITEM_CHAINED) != 0) {
                    nested = item->next;
                    while (nested != 0) {
                        kind_entry = item_type_groups[nested->item_class] +
                               nested->kind;
                        descriptor = kind_entry->variants + nested->variant;
                        if ((descriptor->flags &
                             QMAJIK_DESCRIPTOR_LIST_WHEN_CONTAINED) != 0)
                            draw_inventory_item(nested,
                                                menu_nested_inventory_position);
                        nested = nested->next;
                    }
                }
            }
            ++slot;
        }
    }
    return 0;
}

#undef item_type_groups
/* ===== End inlined source: invdraw.c ===== */
#undef draw_inventory_item
#undef item_descriptor
/* ===== Begin inlined source: equipls.c ===== */
#include "qapi.h"
#include "actors.h"
#include "menus.h"
#include "menudata.h"
/* Equipment-list command. Recovered from MAJIK.EXE. */

#define menu_list_count QMAJIK_MENU_LIST_COUNT_NEAR(menu_display_data)



/* E command: list everything the actor has equipped (mask 0 passes every
   slot) and offer the selection menu; without a slot array there are no
   limbs to wear anything on. */
int list_equipment(qmajik_actor far *actor)
{
    if (actor->equipment_slots != 0) {
        clear_screen_entries();
        draw_actor_inventory(actor, 0);
        if (menu_list_count == 0)
            write_message_line(menu_action_e_not_wearing);
        else
            select_menu_list_record(menu_action_e_equipment, 1);
    } else {
        write_message_line(menu_action_e_no_limbs);
    }
    return 0;
}
/* ===== End inlined source: equipls.c ===== */
