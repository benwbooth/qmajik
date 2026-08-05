#include "qapi.h"
#include "actors.h"
/* In-hand item selector recovered from MAJIK.EXE. */

extern unsigned char item_definition_data;
#define definition_groups \
    ((qmajik_item_kind far * far *)(&item_definition_data + QMAJIK_ITEM_CLASS_POINTER_TABLE_OFFSET))
#ifndef __clang__
extern int clear_screen_entries(void);
#endif
#ifndef __clang__
extern int add_text_list_entry(void far *object, char far *suffix);
#endif
#ifndef __clang__
extern void far *select_menu_list_record();
#endif

#ifdef QMAJIK_NATIVE_DATA_MENU
#define hand_prompt ((char near *)&menu_display_data + 5571)
#else
static char hand_prompt[] = "In hand: ";
#endif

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
    return select_menu_list_record(hand_prompt, 1);
}

#undef definition_groups
