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

/* Sixteen-byte enchantment entry from the item-factory table. */
typedef struct qmajik_enchantment_definition {
    int magnitude;
    /* These three words are present in every recovered table entry but the
       item factory never reads them.  Keeping them as words documents their
       real representation without inventing a meaning. */
    int unused_rule_word_1;
    int unused_rule_word_2;
    int unused_rule_word_3;
    int dice_count;
    int dice_faces;
    int dice_base;
    int unused_trailing_word;
} qmajik_enchantment_definition;

#endif
