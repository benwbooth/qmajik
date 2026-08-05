#ifndef QMAJIK_EFFECT_TYPES_H
#define QMAJIK_EFFECT_TYPES_H

/* Physical layout of one 33-byte master effect/action definition. */
enum qmajik_action_definition_layout {
    QMAJIK_ACTION_PREFIX_BYTES = 3,
    QMAJIK_GONE_PREFIX_BYTES = 2,
    QMAJIK_ACTION_TAIL_BYTES = 2,
    QMAJIK_ACTION_DEFINITION_BYTES = 33,
    QMAJIK_ACTION_GONE_TEXT_OFFSET = 27,
    QMAJIK_ACTION_DETAIL_PARAMETER_INDEX = 1,
    QMAJIK_ACTION_MANA_COST_PARAMETER_INDEX = 1,
    QMAJIK_ACTION_BOOK_DEPTH_PARAMETER_INDEX = 2
};

typedef struct qmajik_action_definition {
    unsigned char definition_parameters[QMAJIK_ACTION_PREFIX_BYTES];
    unsigned char amount_divisor;
    unsigned char glyph;
    char far *name;
    unsigned int flags;
    unsigned int strength;
    int handler;
    int on_lying_handler;
    int on_creature_handler;
    int always_handler;
    int effect_kind;
    unsigned int clear_mask;
    char expiry_parameters[QMAJIK_GONE_PREFIX_BYTES];
    char far *gone_text;
    char definition_tail[QMAJIK_ACTION_TAIL_BYTES];
} qmajik_action_definition;

/* The last two word-sized slots have handler-specific meanings. */
#define QMAJIK_ACTION_DURATION_SCALE(definition) \
    (*(int far *)((definition)->expiry_parameters))
#define QMAJIK_ACTION_CREATED_RECORD_HANDLER(definition) \
    (*(int far *)((definition)->definition_tail))

#endif
