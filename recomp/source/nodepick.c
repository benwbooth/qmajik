#include "qapi.h"
#include "items.h"
/* Spellbook-page selection recovered from MAJIK.EXE. */

#ifndef __clang__
extern void far *find_record_by_tag();
#endif
#ifndef __clang__
extern int add_text_list_entry(void far *object, char far *suffix);
#endif

/* List the pages bound behind a spellbook: walk the items grouped after
   it (flags bit 0 continues the group) and list each whose effect chain
   answers to key 0x464. Returns the last page listed, or null. */
qmajik_item far *list_spellbook_pages(qmajik_item far *node)
{
    qmajik_item far *listed_page;

    listed_page = 0;
    if (node != 0) {
        for (node = node->next; node != 0; node = node->next) {
            if (find_record_by_tag(
                    QMAJIK_FAR_POINTER_WORDS(node->effects).offset,
                    QMAJIK_FAR_POINTER_WORDS(node->effects).segment,
                    QMAJIK_TAG_SPELL_LIBRARY) != 0) {
                add_text_list_entry(node, 0);
                listed_page = node;
            }
            if ((node->flags & QMAJIK_ITEM_CHAINED) == 0)
                break;
        }
    }
    return listed_page;
}
