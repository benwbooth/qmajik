/* Item appraisal (base value, properties, charisma) recovered from MAJIK.EXE. */

/* Effect record view (recomp/NAMING.md pool header): kind word top bit
   0x8000 marks a master-table property; flag bit 1 chains a record to
   the one that follows it. */
struct unnamed_value_record {
    struct unnamed_value_record far *next;
    char previous_link[4];      /* +0x04 */
    unsigned int kind;          /* +0x08 */
    char handler_word[2];       /* +0x0a */
    unsigned int flags;         /* +0x0c */
    char tag_and_strength[4];   /* +0x0e */
    int magnitude;              /* +0x12 */
};

/* 33-byte variant descriptor; the base value sits at +0x10. */
struct value_descriptor {
    char name_and_dice[16];
    int base_value;             /* +0x10 */
    char undecoded_tail[15];
};

/* Eleven-byte kind entry from a class table (catalog 7). */
struct value_kind_entry {
    char undecoded[5];
    struct value_descriptor far *descriptors;   /* +0x05 */
    char rank_flags[2];         /* +0x09 */
};

/* Item record view (recomp/NAMING.md item family). */
struct valued_item {
    char header_to_column[15];  /* +0x00..+0x0e: links, level, descriptor bytes, square */
    unsigned char variant;      /* +0x0f */
    char flags_word[2];         /* +0x10 */
    unsigned char kind;         /* +0x12 */
    unsigned char item_class;   /* +0x13 */
    struct unnamed_value_record far *effects;   /* +0x14 */
};

/* 28-byte stats block view; the status panel pairs base stat +0x0b
   with effect 0x462 (charisma). */
struct charisma_stats {
    char stats_before_charisma[11];
    unsigned char charisma_base;        /* +0x0b */
};

/* Creature record view; only the stats pointer is read. */
struct valuing_actor {
    char record_head[20];
    struct charisma_stats far *stats;   /* +0x14 */
};

extern unsigned char nd003a;
#define value_class_tables \
    ((struct value_kind_entry far * far *)(&nd003a + 16765U))
/* The one variant table whose items are priced per unit: their value
   multiplies by the quantity effect (kind 10). */
#define per_unit_descriptors \
    ((struct value_descriptor far *)(&nd003a + 13179U))

/* Appraise an item: start from its descriptor's base value; per-unit
   kinds multiply it by the quantity effect's magnitude; otherwise each
   master-table property record (kind bit 0x8000) adds 500 per
   magnitude point, skipping flag-chained continuation records.  The
   appraiser's effective charisma (effect 0x462 over base +0x0b) above
   twelve then adjusts the price by (charisma - 24) twelfths - the
   second subtraction is in the original. */
unsigned long calculate_unnamed_effect_value(
    struct valuing_actor far *actor,
    struct valued_item far *object)
{
    struct value_descriptor far *descriptor;
    struct unnamed_value_record far *record;
    unsigned long result;
    register int adjustment;

    descriptor = &value_class_tables[object->item_class]
                 [object->kind]
                     .descriptors[object->variant];
    result = descriptor->base_value;

    if (value_class_tables[object->item_class]
            [object->kind].descriptors ==
        per_unit_descriptors) {
        while ((record = find_record_by_key_8(object->effects, 10)) != 0) {
            result *= record->magnitude;
            return result;
        }
        return result;
    } else {
        record = object->effects;
        while (record != 0) {
            if ((record->kind & 0x8000) != 0)
                result += record->magnitude * 500;
            while (record != 0 && (record->flags & 1) != 0)
                record = record->next;
            if (record != 0)
                record = record->next;
        }
    }

    adjustment = total_actor_effect(actor, 0x462,
                                    actor->stats->charisma_base);
    adjustment -= 12;
    if (adjustment > 0)
        result += (result * (adjustment - 12)) / 12UL;
    return result;
}
