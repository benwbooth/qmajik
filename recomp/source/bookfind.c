#include "qapi.h"
#include "actors.h"
/* Spellbook selection from the pack chain, recovered from MAJIK.EXE. */

typedef qmajik_item linked_item;

extern unsigned char item_definition_data;
#define definition_groups \
    ((char far * far *)(&item_definition_data + QMAJIK_ITEM_CLASS_POINTER_TABLE_OFFSET))
/* The spellbook kind's variant table (item_definition_data+10374); a kind entry whose
   variants pointer (+0x05, catalog 7) is this address is a spellbook. */
#define special_definition \
    (*(char far *)(&item_definition_data + 10374U))
#ifndef __clang__
extern int add_text_list_entry(void far *object, char far *suffix);
#endif

/* List every plain (variant 0) spellbook in the holder's pack: an item
   qualifies when its 11-byte kind entry carries the spellbook variant
   table. Grouped followers (flags bit 0) are skipped past. Returns the
   last spellbook listed, or null when the pack holds none. */
linked_item far *list_pack_spellbooks(qmajik_actor far *holder)
{
    linked_item far *item = holder->inventory;
    linked_item far *listed_spellbook = 0;

    while (item != 0) {
        if (*(void far * far *)(definition_groups[item->item_class] +
                               (unsigned int)item->kind * 11 + 5) ==
                (void far *)&special_definition &&
            item->variant == 0) {
            add_text_list_entry(item, 0);
            listed_spellbook = item;
            while (item != 0) {
                if ((item->flags & 1) == 0)
                    break;
                item = item->next;
            }
        }
        item = item->next;
    }
    return listed_spellbook;
}

#undef special_definition
#undef definition_groups
