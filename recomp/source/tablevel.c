#include "qapi.h"
#include "actors.h"
#include "bestdata.h"

#define creature_kind_table \
    (*(qmajik_actor_kind near (*)[1]) \
         ((unsigned char near *)&bestiary_data + \
          QMAJIK_BESTIARY_KIND_TABLE_OFFSET))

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

#define short_descriptors (*(struct id_kind near (*)[1])((unsigned char near *)&bestiary_data))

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
