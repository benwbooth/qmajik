#ifndef QMAJIK_ITEM_TYPES_H
#define QMAJIK_ITEM_TYPES_H

#include "qconst.h"
#include "records.h"

/* Full 24-byte pooled item record (NAMING-catalog.md section 6). */
typedef struct qmajik_item {
    struct qmajik_item far *next;
    struct qmajik_item far *previous;
    int level;
    unsigned char quality;
    unsigned char appearance;
    unsigned char grade;
    unsigned char row;
    unsigned char column;
    unsigned char variant;
    unsigned int flags;
    unsigned char kind;
    unsigned char item_class;
    qmajik_pool_record far *effects;
} qmajik_item;

/* Container and spellbook records reuse the effect-chain slot for contents. */
#define QMAJIK_ITEM_CONTENTS(item) ((item)->effects)

/* One 33-byte item variant descriptor (NAMING-catalog.md section 7). */
typedef struct qmajik_item_variant {
    char far *name;
    int primary_dice_count;
    int primary_dice_faces;
    int primary_dice_base;
    int secondary_dice_count;
    int secondary_dice_faces;
    int secondary_dice_base;
    int base_value;
    unsigned char rank;
    unsigned char grade;
    unsigned char appearance;
    unsigned int far *enchantments;
    unsigned int far *properties;
    unsigned int categories;
    unsigned int flags;
} qmajik_item_variant;

/* One 11-byte kind entry in an item-class table. */
typedef struct qmajik_item_kind {
    unsigned char glyph;
    char far *name;
    qmajik_item_variant far *variants;
    unsigned int rank_flags;
} qmajik_item_kind;

#endif
