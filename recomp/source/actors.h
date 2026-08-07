#ifndef QMAJIK_ACTOR_TYPES_H
#define QMAJIK_ACTOR_TYPES_H

#include "items.h"

/* Full 28-byte creature statistics block (NAMING-catalog.md section 4). */
typedef struct qmajik_actor_stats {
    unsigned char working_stats[QMAJIK_BASE_STAT_COUNT];
    unsigned char base_stats[QMAJIK_BASE_STAT_COUNT];
    unsigned char to_hit;
    unsigned char damage;
    int maximum_hit_points;
    int hit_points;
    unsigned char maximum_mana;
    unsigned char mana;
    unsigned long experience;
    unsigned char working_pace;
    unsigned char pace;
    unsigned char stealth;
    unsigned char armour_base;
} qmajik_actor_stats;

enum qmajik_actor_template_layout {
    QMAJIK_ACTOR_TEMPLATE_GRANT_WORDS = 6
};

/* One 50-byte bestiary variant template and its 12-byte kind entry. */
typedef struct qmajik_actor_template {
    char far *name;
    unsigned int far *form_name_indices;
    int hit_dice_count;
    int hit_dice_faces;
    int hit_dice_base;
    long experience;
    unsigned char glyph;
    unsigned char armour;
    unsigned char shield;
    unsigned char base_level;
    unsigned char pace;
    unsigned char strength;
    unsigned char intelligence;
    unsigned char agility;
    unsigned char wisdom;
    unsigned char constitution;
    unsigned char charisma;
    unsigned char to_hit;
    unsigned char damage;
    unsigned char armour_base;
    unsigned char stealth_base;
    unsigned char modes;
    int grant_flags[QMAJIK_ACTOR_TEMPLATE_GRANT_WORDS];
    int traits;
    int flags;
} qmajik_actor_template;

typedef struct qmajik_actor_kind {
    qmajik_actor_template far *variants;
    int variant_count;
    /* The category label and its companion word follow each kind's
       variant table.  They occupy the same six bytes that the recovered
       layout formerly exposed as an untyped metadata array. */
    char far *kind_name;
    int kind_name_value;
} qmajik_actor_kind;

/* Six-byte template for one innate effect granted by a bestiary entry. */
typedef struct qmajik_actor_grant {
    unsigned int kind;
    int handler;
    int tag;
} qmajik_actor_grant;

/* The first three entries of an actor's sixteen-slot equipment table. */
typedef struct qmajik_equipped_hands {
    qmajik_item far *right_hand;
    qmajik_item far *left_hand;
    qmajik_item far *shield_arm;
} qmajik_equipped_hands;

/* The actor's +0x20 slot is a pending action far pointer.  The allocator
   clears its two words individually, so retain both typed views. */
typedef union qmajik_pending_action_slot {
    void far *record;
    unsigned int words[QMAJIK_ALLOCATOR_CLEARED_WORDS];
} qmajik_pending_action_slot;

/* Full 49-byte creature record (NAMING-catalog.md section 3). */
typedef struct qmajik_actor {
    struct qmajik_actor far *next;
    struct qmajik_actor far *previous;
    qmajik_pool_record far *effects;
    struct qmajik_actor far *leader;
    struct qmajik_actor far *quarry;
    qmajik_actor_stats far *stats;
    qmajik_item far *inventory;
    qmajik_item far * far *equipment_slots;
    qmajik_pending_action_slot pending_action;
    unsigned int stored_moves;
    unsigned char variant;
    unsigned char kind_index;
    unsigned char level;
    unsigned char armour;
    unsigned char shield;
    unsigned char row;
    unsigned char column;
    unsigned char state_flags;
    unsigned char glyph;
    /* Temperament for ordinary actors; deity ordinal for worshippers. */
    unsigned char temperament;
    unsigned char modes;
} qmajik_actor;

#endif
