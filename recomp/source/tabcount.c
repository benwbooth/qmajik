#include "qapi.h"
#include "actors.h"
/* Definition-table entry counts recovered from MAJIK.EXE. */
#ifndef QMAJIK_OMIT_TEXT_COUNT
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
#endif

#ifndef QMAJIK_OMIT_LINK_COUNT
/* Count the piles on an item chain: records whose flag word has the
   low bit set belong to the pile started by the record before them. */
int count_link_groups(qmajik_item far *record)
{
    int count;

    count = 0;
    while (record != 0) {
        ++count;
        while (record != 0 &&
               (record->flags & QMAJIK_ITEM_CHAINED) != 0)
            record = record->next;
        if (record != 0)
            record = record->next;
    }
    return count;
}
#endif

#ifndef QMAJIK_OMIT_LEVEL_COUNTS
#ifdef QMAJIK_BESTIARY_DATA_OWNER
#define creature_kind_table \
    (*(qmajik_actor_kind near (*)[1]) \
         ((unsigned char near *)&bestiary_data + \
          QMAJIK_BESTIARY_KIND_TABLE_OFFSET))
#else
qmajik_actor_kind creature_kind_table[1];
#endif

/* Count a kind's leading templates whose level passes the gate. */
int count_templates_within_level(int group, int level)
{
    int count;
    qmajik_actor_template far *item;

    count = 0;
    item = creature_kind_table[group].variants;
    while (item->base_level <= level &&
           count < creature_kind_table[group].variant_count) {
        ++item;
        ++count;
    }
    return count;
}

/* A record carrying a zero-terminated descriptor-id list at +0x04. */
struct id_container {
    char before_ids[4];   /* +0x00 no reader recovered here */
    int far *ids;         /* +0x04 descriptor ids; zero ends the list */
};

/* Five-byte short descriptor (catalog 7, table at bestiary_data base 0x45D50);
   the rank byte comes last. */
struct id_kind {
    char detail[4];       /* +0x00 no reader recovered here */
    unsigned char rank;   /* +0x04 rank the count gates on */
};

#ifdef QMAJIK_BESTIARY_DATA_OWNER
#define short_descriptors (*(struct id_kind near (*)[1])((unsigned char near *)&bestiary_data))
#else
struct id_kind short_descriptors[1];
#endif

/* Count the container's leading descriptor ids whose short-descriptor
   rank passes the gate. */
int count_level_ids(struct id_container far *container, int level)
{
    int count;
    int far *id;

    count = 0;
    id = container->ids;
    if (id == 0)
        return 0;
    while (*id != 0 && short_descriptors[*id].rank <= level) {
        ++id;
        ++count;
    }
    return count;
}
#endif
