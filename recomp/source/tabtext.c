#include "qapi.h"
#include "actors.h"
#include "bestdata.h"

qmajik_item_kind far *class_tables[1];

/* Count the kind entries of one class table (image 0xE2AB; the
   factory's count_table_entries). */
int count_kind_entries(int group)
{
    int count;
    qmajik_item_kind far *entry;

    entry = class_tables[group];
    count = 0;
    while (entry->glyph != 0) {
        ++entry;
        ++count;
    }
    return count;
}
