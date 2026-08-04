#include "gstate.h"
/* Class-object allocation and template-driven statistic setup from MAJIK.EXE. */

/* The 28-byte creature stats block (recomp/NAMING.md).  The eight-entry
   base array carries the six base stats plus to-hit (+0x0c) and damage
   (+0x0d); the six working copies at +0x00 are filled from it. */
struct statistic_record {
    unsigned char stat_copy[6];         /* +0x00: working copies of the six stats */
    unsigned char stat_base[8];         /* +0x06: six base stats, then to-hit, damage */
    int maximum_hit_points;             /* +0x0e */
    int hit_points;                     /* +0x10: current hit points */
    unsigned char morale;               /* +0x12: morale/mana pair, rolled 4 + level d4 */
    unsigned char mana;                 /* +0x13: the panel's Mana line */
    unsigned long experience;           /* +0x14 */
    unsigned char pace_now;             /* +0x18: working pace */
    unsigned char pace;                 /* +0x19: pace trait */
    unsigned char stealth;              /* +0x1a: stealth trait */
    unsigned char armour_base;          /* +0x1b: the panel's armour line */
};

/* Full creature-record view (49 bytes; recomp/NAMING.md).  The effects
   pointer at +0x08 is cleared here one word at a time. */
struct class_object {
    struct class_object far *next;      /* +0x00 */
    struct class_object far *previous;  /* +0x04 */
    int effects_offset;                 /* +0x08: low word of the effect-chain pointer */
    int effects_segment;                /* +0x0a: high word of the effect-chain pointer */
    struct class_object far *leader;    /* +0x0c: who it follows */
    void far *quarry;                   /* +0x10: what it has fixed on */
    struct statistic_record far *statistics; /* +0x14: the stats block above */
    void far *inventory;                /* +0x18: pack chain */
    void far *equipment_slots;          /* +0x1c: sixteen slot pointers */
    int spare_words[2];                 /* +0x20: cleared on reuse; no reader found */
    int stored_moves;                   /* +0x24: banked turn credit */
    unsigned char variant;              /* +0x26: variant template index */
    unsigned char kind_index;           /* +0x27: creature-kind index */
    unsigned char level;                /* +0x28 */
    unsigned char armour;               /* +0x29 */
    unsigned char shield;               /* +0x2a */
    unsigned char row;                  /* +0x2b: the square it stands on */
    unsigned char column;               /* +0x2c */
    unsigned char state_flags;          /* +0x2d: 0x20 = hidden, 0x40 = sees hidden, 8 = through walls */
    unsigned char glyph;                /* +0x2e */
    unsigned char temperament;          /* +0x2f: chase-ladder rank */
    unsigned char modes;                /* +0x30: second flags byte, copied minus bit 4 */
};

/* Fifty-byte creature template (recomp/NAMING-catalog.md section 5). */
struct class_definition {
    char far *name;                     /* +0x00: name list */
    void far *form_names;               /* +0x04: per-form name-index table */
    int hit_dice_count;                 /* +0x08 */
    int hit_dice_faces;                 /* +0x0a */
    int hit_dice_base;                  /* +0x0c */
    unsigned long experience;           /* +0x0e */
    unsigned char glyph;                /* +0x12 */
    unsigned char armour;               /* +0x13 */
    unsigned char shield;               /* +0x14 */
    unsigned char base_level;           /* +0x15 */
    unsigned char pace;                 /* +0x16 */
    unsigned char strength;             /* +0x17: stats in the template's odd order */
    unsigned char intelligence;         /* +0x18 */
    unsigned char agility;              /* +0x19 */
    unsigned char wisdom;               /* +0x1a */
    unsigned char constitution;         /* +0x1b */
    unsigned char sixth_stat;           /* +0x1c: sixth stat, identity undetermined */
    unsigned char to_hit;               /* +0x1d */
    unsigned char damage;               /* +0x1e */
    unsigned char armour_base;          /* +0x1f */
    unsigned char stealth_base;         /* +0x20 */
    unsigned char modes;                /* +0x21 */
    int first_grants;                   /* +0x22: one flag word per grant table */
    int second_grants;                  /* +0x24 */
    int third_grants;                   /* +0x26 */
    int fourth_grants;                  /* +0x28 */
    int fifth_grants;                   /* +0x2a */
    int sixth_grants;                   /* +0x2c */
    int traits;                         /* +0x2e: 1 = levelled, 4 = equipped, plus grant bits 11..15 */
    int flags;                          /* +0x30: extras in 0xc00, rank in 0xf000, plus grant bits 0..5 */
};

/* Twelve-byte bestiary kind entry (nd004+0x3144). */
struct class_group {
    struct class_definition far *definitions; /* +0x00: the kind's templates */
    int template_count;                 /* +0x04 */
    unsigned char undecoded_a[6];       /* +0x06: not yet decoded */
};

/* Six-byte grant entry: an effect template of kind/handler/tag words
   (sixteen per table, one table per template flag word). */
struct attribute_definition {
    int kind;                           /* +0x00: effect kind */
    int handler;                        /* +0x02: handler-table index */
    int tag;                            /* +0x04: second identifier */
};

#ifdef QMAJIK_NATIVE_DATA_C0F48
#define class_groups (*(struct class_group near (*)[1])((unsigned char near *)&nd004 + 12612))
#define first_attribute_table (*(struct attribute_definition near (*)[1])((unsigned char near *)&nd004 + 12882))
#define second_attribute_table (*(struct attribute_definition near (*)[1])((unsigned char near *)&nd004 + 12978))
#define third_attribute_table (*(struct attribute_definition near (*)[1])((unsigned char near *)&nd004 + 13074))
#define fourth_attribute_table (*(struct attribute_definition near (*)[1])((unsigned char near *)&nd004 + 13170))
#define fifth_attribute_table (*(struct attribute_definition near (*)[1])((unsigned char near *)&nd004 + 13266))
#define sixth_attribute_table (*(struct attribute_definition near (*)[1])((unsigned char near *)&nd004 + 13362))
#define seventh_attribute_table (*(struct attribute_definition near (*)[1])((unsigned char near *)&nd004 + 13458))
#define eighth_attribute_table (*(struct attribute_definition near (*)[1])((unsigned char near *)&nd004 + 13554))
#else
struct class_group class_groups[1];
struct attribute_definition first_attribute_table[1];
struct attribute_definition second_attribute_table[1];
struct attribute_definition third_attribute_table[1];
struct attribute_definition fourth_attribute_table[1];
struct attribute_definition fifth_attribute_table[1];
struct attribute_definition sixth_attribute_table[1];
struct attribute_definition seventh_attribute_table[1];
struct attribute_definition eighth_attribute_table[1];
#endif

/* The dungeon level driving generation (game state +0x120). */
#define current_generation_level \
    (*(int far *)(QMAJIK_GAME_DATA_BASE + 288U))

extern int random_below(int limit);
#ifndef QMAJIK_ACTOR_TRANSLATION_UNIT
extern int count_class_definitions(int kind_index, int level);
extern int count_class_forms(struct class_definition far *definition,
                             int level);
#endif
extern struct class_object far *allocate_creature_record(void);
/* Fills the prepare_record slots: kind to +0x08, strength to +0x10,
   magnitude to +0x12, tag to +0x0e, handler to +0x0a. */
extern void prepend_effect_record(struct class_object far *object, int kind,
                             int strength, int magnitude, int tag,
                             int handler);
/* Argument order follows the template's hit-dice fields (catalog
   section 5): base, then dice count, then faces. */
extern int roll_dice_total(int base, int count, int faces);
extern void far *allocate_equipment_slots(void);
extern int initialize_creature_extras();
#ifndef QMAJIK_ACTOR_TRANSLATION_UNIT
extern void add_class_attribute(struct class_object far *object,
                                struct attribute_definition far *definition,
                                int level);
#endif

/* The creature factory.  Negative arguments are rolled: kind d22-1,
   variant among those the level allows, form among the template's name
   forms.  Makes one creature plus the extra copies the template flags
   ask for (bits 0xc00), links them into a band behind the first, and
   fills each from the fifty-byte template.  Temperament comes from the
   flags' rank nibble (rank 9 rolls d9-1; rank 10 is mostly timid, else
   wary, after a discarded d3).  Levelled kinds (trait bit 1) scale
   dice, pace, and stats with level; kind 0 instead earns 250 experience
   a level, gains innate effects 0x50/0x41/9 and see-hidden past levels
   10/16/20/25, and paces by depth band (catalog section 18).  Morale is
   4 + level d4.  Equipped kinds (trait bit 4) get a slot bundle and an
   outfit, and every set bit in the six grant words (plus the usable
   bits of traits and flags) attaches its table's effect template. */
struct class_object far *create_creature(kind_index, variant, form, level)
int kind_index;
int variant;
int form;
int level;
{
    struct class_definition far *definitions;
    struct class_definition far *definition;
    struct class_object far *current;
    struct class_object far *root;
    int copies;
    int levelled_pace;
    unsigned char rank;
    register unsigned int index;
    register unsigned int bit;

    level = level < 1 ? current_generation_level / 3 + 1 : level;
    level = level > 30 ? 30 : level;

    if (kind_index < 0)
        kind_index = random_below(22) - 1;

    definitions = class_groups[kind_index].definitions;
    if (variant < 0) {
        index = count_class_definitions(kind_index, level);
        if (index != 0)
            variant = random_below(index) - 1;
        else
            return 0;
    }
    definition = definitions + variant;

    root = current = 0;
    for (copies = (definition->flags & 0xc00) >> 10;
         copies >= 0; --copies) {
        current = allocate_creature_record();
        if (root == 0) {
            root = current;
            current->leader = 0;
            current->next = 0;
            current->previous = 0;
        } else {
            current->next = root->next;
            current->previous = root;
            current->next->previous = current;
            root->next = current;
        }

        current->modes = definition->modes & 0xfb;
        current->effects_segment = 0;
        current->effects_offset = 0;
        current->kind_index = (unsigned char)kind_index;
        current->variant = (unsigned char)variant;
        current->quarry = 0;
        current->glyph = definition->glyph;

        rank = (definition->flags & 0xf000) >> 12;
        if (rank == 10) {
            rank = (unsigned char)(random_below(3) - 1);
            if (random_below(10) < 6)
                current->temperament = 0;
            else
                current->temperament = 6;
        } else {
            if (rank != 9)
                current->temperament = rank;
            else
                current->temperament =
                    (unsigned char)(random_below(9) - 1);
        }

        if (definition->form_names != 0) {
            if (form < 0) {
                index = count_class_forms(definition, level);
                form = index == 0 ? 0 : random_below(index) - 1;
            }
            prepend_effect_record(current, 0x1c, 0, form, 0, 0);
        }

        levelled_pace = 1;
        if ((definition->traits & 1) != 0) {
            if (current->kind_index != 0)
                current->level =
                    (unsigned char)(random_below(4) + level - 1);
            else
                current->level = (unsigned char)level;
            current->level = current->level > 30 ? 30 : current->level;

            current->armour =
                definition->armour +
                (definition->armour *
                 (current->level / 10)) / 4;
            current->shield =
                definition->shield +
                (definition->shield *
                 (current->level / 10)) / 4;
            current->statistics->maximum_hit_points =
                roll_dice_total(definition->hit_dice_base,
                                definition->hit_dice_count +
                                    current->level / 10,
                                definition->hit_dice_faces);
            current->statistics->hit_points =
                current->statistics->maximum_hit_points;
            current->statistics->experience = definition->experience;

            if (current->kind_index != 0) {
                levelled_pace = definition->pace - current->level / 10;
                current->statistics->pace =
                    levelled_pace < 1 ? 1 : (unsigned char)levelled_pace;
            } else {
                current->statistics->experience =
                    definition->experience + current->level * 250;
                if (current->level > 10)
                    prepend_effect_record(current, 0x50, 0,
                                     current->level, 0, 0);
                if (current->level > 16)
                    current->state_flags |= 0x40;
                if (current->level > 20)
                    prepend_effect_record(current, 0x41, 0,
                                     current->level, 0, 0);
                if (current->level > 25)
                    prepend_effect_record(current, 9, 0,
                                     current->level, 0, 0);

                if (current_generation_level < 20)
                    current->statistics->pace = definition->pace;
                else if (current_generation_level < 50)
                    current->statistics->pace =
                        (unsigned char)(random_below(3) + 3);
                else if (current_generation_level < 70)
                    current->statistics->pace =
                        (unsigned char)(random_below(2) + 2);
                else
                    current->statistics->pace =
                        (unsigned char)random_below(2);
            }

            current->statistics->pace_now =
                current->statistics->pace;
            current->statistics->stealth =
                definition->stealth_base + current->level;
            current->statistics->armour_base = definition->armour_base;
            current->statistics->stat_base[0] =
                definition->strength + current->level / 5;
            current->statistics->stat_base[1] =
                definition->agility + current->level / 5;
            current->statistics->stat_base[2] =
                definition->constitution + current->level / 5;
            current->statistics->stat_base[3] =
                definition->intelligence + current->level / 5;
            current->statistics->stat_base[4] =
                definition->wisdom + current->level / 5;
            current->statistics->stat_base[5] =
                definition->sixth_stat + current->level / 5;
            current->statistics->stat_base[6] =
                definition->to_hit + current->level;
            current->statistics->stat_base[7] =
                definition->damage + current->level / 5;
        } else {
            current->level = (unsigned char)(random_below(5) +
                                             definition->base_level - 1);
            current->level = current->level > 30 ? 30 : current->level;
            current->armour = definition->armour;
            current->shield = definition->shield;
            current->statistics->maximum_hit_points =
                roll_dice_total(definition->hit_dice_base,
                                definition->hit_dice_count,
                                definition->hit_dice_faces);
            current->statistics->hit_points =
                current->statistics->maximum_hit_points;
            current->statistics->experience = definition->experience;
            current->statistics->pace = definition->pace;
            current->statistics->pace_now =
                current->statistics->pace;
            current->statistics->stealth = definition->stealth_base;
            current->statistics->armour_base = definition->armour_base;
            current->statistics->stat_base[0] = definition->strength;
            current->statistics->stat_base[1] = definition->agility;
            current->statistics->stat_base[2] = definition->constitution;
            current->statistics->stat_base[3] = definition->intelligence;
            current->statistics->stat_base[4] = definition->wisdom;
            current->statistics->stat_base[5] = definition->sixth_stat;
            current->statistics->stat_base[6] = definition->to_hit;
            current->statistics->stat_base[7] = definition->damage;
        }

        current->statistics->stat_copy[0] = current->statistics->stat_base[0];
        current->statistics->stat_copy[1] = current->statistics->stat_base[1];
        current->statistics->stat_copy[2] = current->statistics->stat_base[2];
        current->statistics->stat_copy[3] = current->statistics->stat_base[3];
        current->statistics->stat_copy[4] = current->statistics->stat_base[4];
        current->statistics->stat_copy[5] = current->statistics->stat_base[5];

        current->statistics->morale =
            (unsigned char)roll_dice_total(4, level, 4);
        current->statistics->mana =
            current->statistics->morale;

        if ((definition->traits & 4) != 0) {
            current->equipment_slots = allocate_equipment_slots();
            initialize_creature_extras(current, level);
        }

        bit = 1;
        for (index = 0; index < 16; ++index) {
            if ((definition->first_grants & bit) != 0)
                add_class_attribute(current,
                                    first_attribute_table + index,
                                    current->level);
            bit <<= 1;
        }

        bit = 1;
        for (index = 0; index < 16; ++index) {
            if ((definition->second_grants & bit) != 0)
                add_class_attribute(current,
                                    second_attribute_table + index,
                                    current->level);
            bit <<= 1;
        }

        bit = 1;
        for (index = 0; index < 16; ++index) {
            if ((definition->third_grants & bit) != 0) {
                if (bit == 8)
                    current->state_flags |= 0x40;
                else if (bit == 0x10)
                    current->state_flags |= 0x20;
                else
                    add_class_attribute(current,
                                        third_attribute_table + index,
                                        current->level);
            }
            bit <<= 1;
        }

        bit = 1;
        for (index = 0; index < 16; ++index) {
            if ((definition->fourth_grants & bit) != 0) {
                if (bit != 0x1000)
                    add_class_attribute(current,
                                        fourth_attribute_table + index,
                                        current->level);
                else
                    current->state_flags |= 8;
            }
            bit <<= 1;
        }

        bit = 1;
        for (index = 0; index < 16; ++index) {
            if ((definition->fifth_grants & bit) != 0)
                add_class_attribute(current,
                                    fifth_attribute_table + index,
                                    current->level);
            bit <<= 1;
        }

        bit = 1;
        for (index = 0; index < 16; ++index) {
            if ((definition->sixth_grants & bit) != 0)
                add_class_attribute(current,
                                    sixth_attribute_table + index,
                                    current->level);
            bit <<= 1;
        }

        bit = 0x800;
        for (index = 11; index < 16; ++index) {
            if (index != 12 &&
                (definition->traits & bit) != 0)
                add_class_attribute(current,
                                    seventh_attribute_table + index,
                                    current->level);
            bit <<= 1;
        }

        bit = 1;
        for (index = 0; index < 6; ++index) {
            if ((definition->flags & bit) != 0)
                add_class_attribute(current,
                                    eighth_attribute_table + index,
                                    current->level);
            bit <<= 1;
        }
    }
    return root;
}
