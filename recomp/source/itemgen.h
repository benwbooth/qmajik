#ifndef QMAJIK_ITEM_GENERATION_TYPES_H
#define QMAJIK_ITEM_GENERATION_TYPES_H

#include "items.h"

/* Effect record in the item factory's typed kind/tag vocabulary. */
typedef struct qmajik_factory_effect_record {
    struct qmajik_factory_effect_record far *next;
    struct qmajik_factory_effect_record far *previous;
    qmajik_effect_kind kind;
    int handler;
    int flags;
    qmajik_effect_tag tag;
    int strength;
    int magnitude;
} qmajik_factory_effect_record;

/* Ten-byte property template stored in the item-factory data segment. */
typedef struct qmajik_generation_template {
    unsigned int kind;
    unsigned int into_handler;
    int into_tag;
    int magnitude;
    unsigned int chain;
} qmajik_generation_template;

/* Master-definition fields interpreted by item generation. */
typedef struct qmajik_generation_definition {
    char entry_header[QMAJIK_MASTER_HEADER_BYTES];
    unsigned char generation_level;
    char glyph_name_and_flags[QMAJIK_MASTER_DETAIL_BYTES];
    int strength;
    int handler;
    char dispatch_and_expiry_fields[QMAJIK_MASTER_DISPATCH_BYTES];
} qmajik_generation_definition;

/* Sixteen-byte enchantment entry from the item-factory table. */
typedef struct qmajik_enchantment_definition {
    int magnitude;
    char effect_template_fields[QMAJIK_ENCHANTMENT_FIELDS_BYTES];
    int dice_count;
    int dice_faces;
    int dice_base;
    char entry_tail[QMAJIK_ENCHANTMENT_TAIL_BYTES];
} qmajik_enchantment_definition;

/* Narrow magnitude-only view retained because curse inversion treats the
   word as unsigned when it flips the sign bit. */
typedef struct qmajik_effect_magnitude_view {
    char record_head[QMAJIK_EFFECT_MAGNITUDE_OFFSET];
    unsigned int magnitude;
} qmajik_effect_magnitude_view;

/* Effect-chain view used while linking generated property records. */
typedef struct qmajik_generation_record {
    struct qmajik_generation_record far *next;
    struct qmajik_generation_record far *previous;
    char kind_and_handler[QMAJIK_EFFECT_KIND_HANDLER_BYTES];
    unsigned int flags;
} qmajik_generation_record;

#ifndef QMAJIK_ITEM_DEFINITION_DATA_OWNER
extern qmajik_item_kind far *factory_class_tables[];
extern qmajik_generation_template generation_templates[];
#endif

#endif
