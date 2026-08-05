#include "qapi.h"
#include "items.h"
/* Level-gated item identification recovered from MAJIK.EXE. */

enum item_identification_rule {
    ITEM_IDENTIFICATION_LEVEL_MARGIN = 1
};

#ifndef QMAJIK_MESSAGE_BUFFER_DECLARED
extern char far message_buffer[];
#endif
#ifndef level_text
static char level_text[] = "a";
#endif
static char level_rejected_text[] = "item is too high level";

/* Identify an item when the effect's level reaches one below the
   item's level: set the identified flag (0x2) and name the item;
   otherwise report it as too high level. */
int identify_item_by_level(qmajik_item far *item,
                           qmajik_pool_record far *source)
{
    if (source->magnitude >=
        item->level - ITEM_IDENTIFICATION_LEVEL_MARGIN) {
        item->flags |= QMAJIK_ITEM_IDENTIFIED;
        strcpy(message_buffer, level_text);
        strcat(message_buffer, format_item_display_name(item));
        write_message_line(message_buffer);
    } else {
        write_message_line(level_rejected_text);
    }
    return 1;
}
