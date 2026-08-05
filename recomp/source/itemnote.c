#include "qapi.h"
#include "actors.h"
#include "menus.h"
/* Definition-filtered item notification recovered from MAJIK.EXE. */

extern unsigned char item_definition_data;
#define itemnote_class_tables \
    ((qmajik_item_kind far * far *) \
         (&item_definition_data + QMAJIK_ITEM_CLASS_POINTER_TABLE_OFFSET))
#ifndef QMAJIK_MENU_TRANSLATION_UNIT
#ifndef __clang__
extern void clear_item_notification_context(void);
#endif
#ifndef __clang__
extern void notify_item(qmajik_item far *item, void far *context);
#endif
#ifndef __clang__
extern qmajik_item far *
    finish_item_notifications(char far *message, int mode);
#endif
#endif
#ifndef __clang__
extern int write_message_line(char far *message);
#endif

#ifdef QMAJIK_NATIVE_DATA_MENU
#define primary_item_context \
    (*(void far * near *)((unsigned char near *)&menu_display_data + \
                         QMAJIK_MENU_RIGHT_HAND_LABEL_OFFSET))
#define secondary_item_context \
    (*(void far * near *)((unsigned char near *)&menu_display_data + \
                         QMAJIK_MENU_LEFT_HAND_LABEL_OFFSET))
#define item_notification_mode \
    QMAJIK_MENU_LIST_COUNT_NEAR(menu_display_data)
#define no_item_notification_message ((char near *)&menu_display_data + 5537)
#define item_notification_message ((char near *)&menu_display_data + 5559)
#else
void far *primary_item_context;
void far *secondary_item_context;
int item_notification_mode;
char no_item_notification_message[] = "No applicable objects";
char item_notification_message[] = "Which one: ";
#endif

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
        write_message_line(no_item_notification_message);
        return 0;
    }
    current = finish_item_notifications(item_notification_message, 0);
    return current;
}

#undef itemnote_class_tables
