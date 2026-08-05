#include "qapi.h"
#include "actors.h"
#include "effects.h"
/* Corpse-name formatting helper recovered from MAJIK.EXE. */

enum corpse_layout {
    CORPSE_BESTIARY_GROUP_OFFSET = 12612,
    CORPSE_SUFFIX_OFFSET = 16858
};

enum corpse_effect_rule {
    CORPSE_DEFAULT_VARIANT_INDEX = 146
};

#define CORPSE_DEFAULT_EFFECT \
    (QMAJIK_MASTER_VARIANT_MARK | CORPSE_DEFAULT_VARIANT_INDEX)

#ifdef QMAJIK_BESTIARY_DATA_OWNER
#define corpse_name_groups \
    ((qmajik_actor_kind near *) \
         ((unsigned char near *)&bestiary_data + \
          CORPSE_BESTIARY_GROUP_OFFSET))
#define corpse_suffix \
    ((char near *)&bestiary_data + CORPSE_SUFFIX_OFFSET)
#else
qmajik_actor_kind corpse_name_groups[1];
#define corpse_suffix " corpse"
#endif

#ifndef __clang__
extern char far *strcpy(char far *destination, char far *source);
#endif
#ifndef __clang__
extern char far *strcat(char far *destination, char far *source);
#endif

extern unsigned char master_variant_table_end;
/* The master variant table (0x4CA50), reached through the tail anchor. */
#define kind_properties \
    ((qmajik_action_definition far *) \
         ((unsigned char far *)&master_variant_table_end - QMAJIK_MASTER_VARIANT_TABLE_BACK_OFFSET))
/* Strength and handler for the default 0x8092 entry below; the macro
   names are pinned by the fragment manifests. */
#define default_entry_value_10 \
    (*(int far *)(&master_variant_table_end + 572U))
#define default_entry_value_0a \
    (*(int far *)(&master_variant_table_end + 574U))
#ifndef __clang__
extern qmajik_pool_record far *allocate_pool_record(void);
#endif
#ifndef __clang__
extern int set_record_state();
#endif

/* Formats "<template name> corpse" from the kind-0x8d record's stored
   creature coordinates.  The name is built in a stack buffer whose
   address is returned, as the original binary does.  The first two
   arguments are ignored. */
char far *format_corpse_name(int dispatch_context, int dispatch_code,
                             qmajik_pool_record far *record)
{
    char text[40];
    qmajik_actor_template far *variants;
    char far *name;

    variants = corpse_name_groups[record->strength].variants;
    name = variants[record->magnitude].name;
    strcpy(text, name);
    strcat(text, corpse_suffix);
    return text;
}

/* Attaches one granted effect to the creature from a six-byte template:
   kind and tag come from the template, magnitude from the caller.  When
   the kind's top bit is set the low fifteen bits index the master
   variant table, which supplies the strength and (when the template
   leaves it zero) the handler. */
int add_described_entry(qmajik_actor far *owner,
                        qmajik_actor_grant far *descriptor,
                        int magnitude)
{
    qmajik_pool_record far *entry;

    entry = allocate_pool_record();
    entry->kind = descriptor->kind;
    entry->magnitude = magnitude;
    entry->tag = descriptor->tag;
    if (descriptor->handler != 0)
        entry->handler = descriptor->handler;
    else if ((descriptor->kind & QMAJIK_MASTER_VARIANT_MARK) != 0)
        entry->handler =
            kind_properties[descriptor->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK].handler;
    if ((descriptor->kind & QMAJIK_MASTER_VARIANT_MARK) != 0)
        entry->strength =
            kind_properties[descriptor->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK].strength;
    else
        entry->strength = 0;
    entry->flags = 0;
    entry->next = owner->effects;
    entry->previous = 0;
    if (owner->effects != 0)
        entry->next->previous = entry;
    owner->effects = entry;
    return 0;
}

/* Attaches the stock effect kind 0x8092 (master variant 0x92, tag 0x3f3)
   at the creature's own level, then arms the record with mode 1. */
int add_default_entry(qmajik_actor far *owner)
{
    qmajik_pool_record far *entry;

    entry = allocate_pool_record();
    entry->kind = CORPSE_DEFAULT_EFFECT;
    entry->magnitude = owner->level;
    entry->tag = QMAJIK_TAG_CORPSE_DEFAULT_EFFECT;
    entry->handler = default_entry_value_0a;
    entry->strength = default_entry_value_10;
    entry->flags = 0;
    entry->next = owner->effects;
    entry->previous = 0;
    if (owner->effects != 0)
        entry->next->previous = entry;
    owner->effects = entry;
    set_record_state(owner, QMAJIK_STATE_START_HUNTING);
    return 0;
}

#undef CORPSE_DEFAULT_EFFECT
#undef corpse_name_groups
