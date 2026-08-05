#include "items.h"
/* Appraise an item from its base value, properties, and seller charisma. */

/* Effect record view (recomp/NAMING.md pool header): kind word top bit
   0x8000 marks a master-table property; flag bit 1 chains a record to
   the one that follows it. */
struct appraisal_effect {
    struct appraisal_effect far *next;
    struct appraisal_effect far *previous;
    unsigned int kind;
    int handler_index;
    unsigned int flags;
    int tag;
    int strength;
    int magnitude;
};

/* 33-byte variant descriptor; the base value sits at +0x10. */
/* Eleven-byte kind entry from a class table (catalog 7). */
/* Item record view (recomp/NAMING.md item family). */
/* 28-byte stats block view; the status panel pairs base stat +0x0b
   with effect 0x462 (charisma). */
struct charisma_stats {
    char stats_before_charisma[QMAJIK_CHARISMA_STAT_OFFSET];
    unsigned char charisma_base;        /* +0x0b */
};

/* Creature record view; only the stats pointer is read. */
struct valuing_actor {
    char record_header[QMAJIK_POOL_RECORD_BYTES];
    struct charisma_stats far *stats;   /* +0x14 */
};

extern unsigned char item_definition_data;
#define value_class_tables \
    ((qmajik_item_kind far * far *)(&item_definition_data + \
        QMAJIK_ITEM_CLASS_POINTER_TABLE_OFFSET))
/* The one variant table whose items are priced per unit: their value
   multiplies by the quantity effect (kind 10). */
#define per_unit_descriptors \
    ((qmajik_item_variant far *)(&item_definition_data + \
        QMAJIK_PER_UNIT_VARIANT_TABLE_OFFSET))

/* Appraise an item: start from its descriptor's base value; per-unit
   kinds multiply it by the quantity effect's magnitude; otherwise each
   master-table property record (kind bit 0x8000) adds 500 per
   magnitude point, skipping flag-chained continuation records.  The
   appraiser's effective charisma (effect 0x462 over base +0x0b) above
   twelve then adjusts the price by (charisma - 24) twelfths - the
   second subtraction is in the original. */
unsigned long appraise_item(
    struct valuing_actor far *actor,
    qmajik_item far *object)
{
    qmajik_item_variant far *descriptor;
    struct appraisal_effect far *record;
    unsigned long appraised_value;
    register int adjustment;

    descriptor = &value_class_tables[object->item_class]
                 [object->kind]
                     .variants[object->variant];
    appraised_value = descriptor->base_value;

    if (value_class_tables[object->item_class]
            [object->kind].variants ==
        per_unit_descriptors) {
        while ((record = find_record_by_kind(
                    object->effects, QMAJIK_EFFECT_QUANTITY)) != 0) {
            appraised_value *= record->magnitude;
            return appraised_value;
        }
        return appraised_value;
    } else {
        record = object->effects;
        while (record != 0) {
            if ((record->kind & QMAJIK_MASTER_VARIANT_MARK) != 0)
                appraised_value += record->magnitude *
                                   QMAJIK_PROPERTY_VALUE_PER_MAGNITUDE;
            while (record != 0 &&
                   (record->flags & QMAJIK_RECORD_RUN_CONTINUES) != 0)
                record = record->next;
            if (record != 0)
                record = record->next;
        }
    }

    adjustment = total_actor_effect(actor, QMAJIK_TAG_CHARISMA,
                                    actor->stats->charisma_base);
    adjustment -= QMAJIK_AVERAGE_CHARISMA;
    if (adjustment > 0)
        appraised_value +=
            (appraised_value * (adjustment - QMAJIK_AVERAGE_CHARISMA)) /
            QMAJIK_CHARISMA_PRICE_DIVISOR;
    return appraised_value;
}
