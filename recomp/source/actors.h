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

/* Index into bestiary_data.name_entries, used by a template's form list. */
typedef unsigned int qmajik_bestiary_name_index;

/* Non-ASCII glyph codes used by the original character-cell font.  Ordinary
   printable glyphs in the template table are written as C character
   constants; these seven values need names because they are font indices. */
enum qmajik_actor_template_glyph {
    TPLG_FAIRY = 15,
    TPLG_SPIRIT = 232,
    TPLG_GROAN = 246,
    TPLG_DEMON = 168,
    TPLG_DEVIL = 235,
    TPLG_WATER = 167,
    TPLG_EARTH = 219
};

/* The first ten bytes of a template describe its hit-point roll and the
   experience value awarded for the resulting creature. */
typedef struct qmajik_actor_template_hit_dice {
    int count;
    int faces;
    int base;
    long experience;
} qmajik_actor_template_hit_dice;

/* Byte-valued fields copied into a newly-created creature.  The order is
   the serialized order, which is intentionally not the same as the order
   in qmajik_actor_stats. */
typedef struct qmajik_actor_template_attributes {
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
} qmajik_actor_template_attributes;

/* Each word is a bitset selecting an entry from one of the eight class
   grant tables.  The first six are stored in every creature template; the
   seventh and eighth tables are selected by traits and flags respectively. */
typedef struct qmajik_actor_template_grant_masks {
    int first_table;
    int second_table;
    int third_table;
    int fourth_table;
    int fifth_table;
    int sixth_table;
} qmajik_actor_template_grant_masks;

/* One 50-byte bestiary variant template and its 12-byte kind entry. */
typedef struct qmajik_actor_template {
    char far *name;
    qmajik_bestiary_name_index far *form_name_indices;
    qmajik_actor_template_hit_dice hit_dice;
    qmajik_actor_template_attributes attributes;
    qmajik_actor_template_grant_masks grant_masks;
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
    qmajik_effect_kind kind;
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
