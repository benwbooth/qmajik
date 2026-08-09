#ifndef QMAJIK_EFFECT_TYPES_H
#define QMAJIK_EFFECT_TYPES_H

/* Casting requirements stored at the head of every action definition. */
typedef struct qmajik_action_requirements {
    unsigned char action_cost;
    unsigned char mana_cost;
    unsigned char spell_level;
} qmajik_action_requirements;

/* Physical layout of one 33-byte master effect/action definition. */
typedef struct qmajik_action_definition {
    qmajik_action_requirements requirements;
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
    union qmajik_action_applicability {
        unsigned int clear_mask;
        unsigned int required_creature_kind;
    } applicability;
    union qmajik_action_expiry {
        int duration_scale;
        int required_creature_variant;
    } expiry;
    char far *gone_text;
    int created_record_handler;
} qmajik_action_definition;

#endif
