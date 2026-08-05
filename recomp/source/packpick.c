#include "qapi.h"
#include "actors.h"
/* Build and present a filtered carried-inventory menu. */

extern unsigned char item_definition_data;
#define pack_definition_groups \
    ((qmajik_item_kind far * far *) \
         (&item_definition_data + QMAJIK_ITEM_CLASS_POINTER_TABLE_OFFSET))
#ifndef __clang__
extern int clear_screen_entries();
#endif
#ifndef __clang__
extern int add_text_list_entry(void far *object, char far *suffix);
#endif
#ifndef __clang__
extern void far *select_menu_list_record();
#endif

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
#ifdef QMAJIK_NATIVE_DATA_MENU
    return select_menu_list_record(
        (char near *)&menu_display_data + QMAJIK_IN_PACK_PROMPT_OFFSET,
        QMAJIK_MENU_REQUIRES_SELECTION);
#else
    return select_menu_list_record("In pack", QMAJIK_MENU_REQUIRES_SELECTION);
#endif
}

#undef pack_definition_groups
