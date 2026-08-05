#include "qapi.h"
#include "actors.h"
/* Held-item selection and potion application recovered from MAJIK.EXE. */

enum held_item_potion_rule {
    HELD_ITEM_SHATTER_CHANCE_SCALE = 2
};

/* The potion's effect record; only its magnitude is read. */
extern int drop_choice_count;
extern unsigned char far menu_display_data;
#define drop_choice_count (*(int far *)(&menu_display_data + 3780))
static char drop_nothing_message[] = "nothing in hand!";
static char drop_choice_prompt[] = "which hand? ";
static char drop_missing_message[] = "must have item in hand!";
static char drop_finished_message[] = "it explodes into fine shards";

/* Offer the items held in the hands, apply the potion effect to the
   chosen one, and give it an amount-scaled chance of shattering (the
   slot is cleared and the item's chain released). */
int apply_potion_to_held_item(qmajik_actor far *actor,
                              qmajik_pool_record far *source)
{
    qmajik_item far *item;

    clear_screen_entries();
    item = actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT];
    if (item != 0)
        add_text_list_entry(item, (char far *)0);

    item = actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT];
    if (item != 0 &&
        item != actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] &&
        item != actor->equipment_slots[QMAJIK_SHIELD_ARM_SLOT])
        add_text_list_entry(item, (char far *)0);

    if (drop_choice_count == 0) {
        write_message_line(drop_nothing_message);
    } else {
        if (drop_choice_count > 1) {
            item = select_menu_list_record(drop_choice_prompt, 1);
        } else {
            if ((item = actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT]) == 0)
                item = actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT];
        }

        if (item == 0) {
            write_message_line(drop_missing_message);
        } else if (apply_potion_effect(item, source) &&
                   random_below(QMAJIK_PERCENT_ROLL_FACES) <
                       source->magnitude * HELD_ITEM_SHATTER_CHANCE_SCALE) {
            if (actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] == item)
                actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] = 0;
            if (actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] == item)
                actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] = 0;
            release_item_chain(item);
            play_sound_effect(QMAJIK_SOUND_CRACKLE_DESCENDING);
            write_message_line(drop_finished_message);
        }
    }
    return 0;
}

#undef drop_choice_count
