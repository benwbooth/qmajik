#include "qapi.h"
#include "gstate.h"
/* Class-object allocation and template-driven statistic setup from MAJIK.EXE. */

enum class_stat_index {
    CLASS_STAT_STRENGTH = 0,
    CLASS_STAT_AGILITY,
    CLASS_STAT_CONSTITUTION,
    CLASS_STAT_INTELLIGENCE,
    CLASS_STAT_WISDOM,
    CLASS_STAT_CHARISMA,
    CLASS_STAT_TO_HIT,
    CLASS_STAT_DAMAGE,
    CLASS_STAT_SLOT_COUNT
};

enum class_data_layout {
    CLASS_GROUPS_OFFSET = 12612,
    CLASS_FIRST_ATTRIBUTE_TABLE_OFFSET = 12882,
    CLASS_SECOND_ATTRIBUTE_TABLE_OFFSET = 12978,
    CLASS_THIRD_ATTRIBUTE_TABLE_OFFSET = 13074,
    CLASS_FOURTH_ATTRIBUTE_TABLE_OFFSET = 13170,
    CLASS_FIFTH_ATTRIBUTE_TABLE_OFFSET = 13266,
    CLASS_SIXTH_ATTRIBUTE_TABLE_OFFSET = 13362,
    CLASS_SEVENTH_ATTRIBUTE_TABLE_OFFSET = 13458,
    CLASS_EIGHTH_ATTRIBUTE_TABLE_OFFSET = 13554
};

enum class_generation_rule {
    CLASS_MINIMUM_LEVEL = 1,
    CLASS_GENERATION_LEVEL_DIVISOR = 3,
    CLASS_LEVEL_VARIATION_ROLL = 4,
    CLASS_NONLEVELLED_LEVEL_ROLL = 5,
    CLASS_LEVEL_SCALING_DIVISOR = 10,
    CLASS_DEFENCE_SCALING_DIVISOR = 4,
    CLASS_STAT_SCALING_DIVISOR = 5,
    CLASS_HERO_KIND_INDEX = 0,
    CLASS_HERO_EXPERIENCE_PER_LEVEL = 250,
    CLASS_HERO_FIRST_POWER_LEVEL = 10,
    CLASS_HERO_SEE_HIDDEN_LEVEL = 16,
    CLASS_HERO_SECOND_POWER_LEVEL = 20,
    CLASS_HERO_THIRD_POWER_LEVEL = 25,
    CLASS_SHALLOW_DEPTH_LIMIT = 20,
    CLASS_MIDDLE_DEPTH_LIMIT = 50,
    CLASS_DEEP_DEPTH_LIMIT = 70,
    CLASS_SHALLOW_PACE_ROLL = 3,
    CLASS_SHALLOW_PACE_BASE = 3,
    CLASS_MIDDLE_PACE_ROLL = 2,
    CLASS_MIDDLE_PACE_BASE = 2,
    CLASS_DEEP_PACE_ROLL = 2,
    CLASS_MORALE_BASE = 4,
    CLASS_MORALE_DIE_FACES = 4,
    CLASS_GRANT_TABLE_BITS = 16,
    CLASS_FIRST_GRANT_BIT = 1,
    CLASS_TRAIT_GRANT_FIRST_INDEX = 11,
    CLASS_TRAIT_GRANT_EXCLUDED_INDEX = 12,
    CLASS_FLAGS_GRANT_BITS = 6
};

enum class_temperament_rule {
    CLASS_RANDOM_TEMPERAMENT_RANK = 9,
    CLASS_TIMID_TEMPERAMENT_RANK = 10,
    CLASS_RANDOM_TEMPERAMENT_ROLL = 9,
    CLASS_TIMID_DISCARDED_ROLL = 3,
    CLASS_TIMID_TEST_ROLL = 10,
    CLASS_TIMID_TEST_LIMIT = 6,
    CLASS_TIMID_TEMPERAMENT = 0,
    CLASS_WARY_TEMPERAMENT = 6
};

enum class_innate_effect_kind {
    CLASS_FORM_EFFECT = 28,
    CLASS_HERO_FIRST_POWER_EFFECT = 80,
    CLASS_HERO_SECOND_POWER_EFFECT = 65,
    CLASS_HERO_THIRD_POWER_EFFECT = 9
};

/* These are masks rather than quantities, so hexadecimal preserves their
   bit layout.  The rank mask needs U because it does not fit Turbo C's
   16-bit signed int, matching the type of the original 0xf000 literal. */
#define CLASS_EXTRA_COPY_MASK 0x0c00
#define CLASS_EXTRA_COPY_SHIFT 10
#define CLASS_TEMPERAMENT_RANK_MASK 0xf000U
#define CLASS_TEMPERAMENT_RANK_SHIFT 12
#define CLASS_LEVELLED_TRAIT 0x0001
#define CLASS_EQUIPPED_TRAIT 0x0004
#define CLASS_THIRD_GRANT_SEES_HIDDEN 0x0008
#define CLASS_THIRD_GRANT_HIDDEN 0x0010
#define CLASS_FOURTH_GRANT_THROUGH_WALLS 0x1000
#define CLASS_TRAIT_GRANT_FIRST_BIT 0x0800

#ifdef QMAJIK_BESTIARY_DATA_OWNER
#define class_groups (*(qmajik_actor_kind near (*)[1])((unsigned char near *)&bestiary_data + CLASS_GROUPS_OFFSET))
#define first_attribute_table (*(qmajik_actor_grant near (*)[1])((unsigned char near *)&bestiary_data + CLASS_FIRST_ATTRIBUTE_TABLE_OFFSET))
#define second_attribute_table (*(qmajik_actor_grant near (*)[1])((unsigned char near *)&bestiary_data + CLASS_SECOND_ATTRIBUTE_TABLE_OFFSET))
#define third_attribute_table (*(qmajik_actor_grant near (*)[1])((unsigned char near *)&bestiary_data + CLASS_THIRD_ATTRIBUTE_TABLE_OFFSET))
#define fourth_attribute_table (*(qmajik_actor_grant near (*)[1])((unsigned char near *)&bestiary_data + CLASS_FOURTH_ATTRIBUTE_TABLE_OFFSET))
#define fifth_attribute_table (*(qmajik_actor_grant near (*)[1])((unsigned char near *)&bestiary_data + CLASS_FIFTH_ATTRIBUTE_TABLE_OFFSET))
#define sixth_attribute_table (*(qmajik_actor_grant near (*)[1])((unsigned char near *)&bestiary_data + CLASS_SIXTH_ATTRIBUTE_TABLE_OFFSET))
#define seventh_attribute_table (*(qmajik_actor_grant near (*)[1])((unsigned char near *)&bestiary_data + CLASS_SEVENTH_ATTRIBUTE_TABLE_OFFSET))
#define eighth_attribute_table (*(qmajik_actor_grant near (*)[1])((unsigned char near *)&bestiary_data + CLASS_EIGHTH_ATTRIBUTE_TABLE_OFFSET))
#else
qmajik_actor_kind class_groups[1];
qmajik_actor_grant first_attribute_table[1];
qmajik_actor_grant second_attribute_table[1];
qmajik_actor_grant third_attribute_table[1];
qmajik_actor_grant fourth_attribute_table[1];
qmajik_actor_grant fifth_attribute_table[1];
qmajik_actor_grant sixth_attribute_table[1];
qmajik_actor_grant seventh_attribute_table[1];
qmajik_actor_grant eighth_attribute_table[1];
#endif

/* The dungeon level driving generation (game state +0x120). */
#define current_generation_level \
    (*(int far *)(QMAJIK_GAME_DATA_BASE + QMAJIK_DUNGEON_LEVEL_OFFSET))

#ifndef __clang__
extern int random_below(int limit);
#endif
#ifndef QMAJIK_ACTOR_TRANSLATION_UNIT
#ifndef __clang__
extern int count_class_definitions(int kind_index, int level);
#endif
#ifndef __clang__
extern int count_class_forms(qmajik_actor_template far *definition,
                             int level);
#endif
#endif
#ifndef __clang__
extern qmajik_actor far *allocate_creature_record(void);
#endif
/* Fills the prepare_record slots: kind to +0x08, strength to +0x10,
   magnitude to +0x12, tag to +0x0e, handler to +0x0a. */
#ifndef __clang__
extern void prepend_effect_record(qmajik_actor far *object, int kind,
                             int strength, int magnitude, int tag,
                             int handler);
#endif
/* Argument order follows the template's hit-dice fields (catalog
   section 5): base, then dice count, then faces. */
#ifndef __clang__
extern int roll_dice_total(int base, int count, int faces);
#endif
#ifndef __clang__
extern void far *allocate_equipment_slots(void);
#endif
#ifndef __clang__
extern int initialize_creature_extras();
#endif
#ifndef QMAJIK_ACTOR_TRANSLATION_UNIT
#ifndef __clang__
extern void add_class_attribute(qmajik_actor far *object,
                                qmajik_actor_grant far *definition,
                                int level);
#endif
#endif

/* The creature factory.  Negative arguments are rolled: kind d22-1,
   variant among those the level allows, form among the template's name
   forms.  Makes one creature plus the extra copies the template flags
   ask for, links them into a band behind the first, and
   fills each from the fifty-byte template.  Temperament comes from the
   flags' rank nibble (rank 9 rolls d9-1; rank 10 is mostly timid, else
   wary, after a discarded d3).  Levelled kinds (trait bit 1) scale
   dice, pace, and stats with level; the hero kind instead earns bonus
   experience, gains three innate powers and see-hidden at named level
   thresholds, and paces by depth band (catalog section 18).  Morale is
   4 + level d4.  Equipped kinds (trait bit 4) get a slot bundle and an
   outfit, and every set bit in the six grant words (plus the usable
   bits of traits and flags) attaches its table's effect template. */
qmajik_actor far *create_creature(kind_index, variant, form, level)
int kind_index;
int variant;
int form;
int level;
{
    qmajik_actor_template far *definitions;
    qmajik_actor_template far *definition;
    qmajik_actor far *current_creature;
    qmajik_actor far *pack_leader;
    int remaining_copies;
    int levelled_pace;
    unsigned char temperament_rank;
    register unsigned int table_index;
    register unsigned int grant_bit;

    level = level < CLASS_MINIMUM_LEVEL
        ? current_generation_level / CLASS_GENERATION_LEVEL_DIVISOR +
              CLASS_MINIMUM_LEVEL
        : level;
    level = level > QMAJIK_FACTORY_MAXIMUM_LEVEL
        ? QMAJIK_FACTORY_MAXIMUM_LEVEL
        : level;

    if (kind_index < 0)
        kind_index = random_below(QMAJIK_CREATURE_KIND_COUNT) - 1;

    definitions = class_groups[kind_index].variants;
    if (variant < 0) {
        table_index = count_class_definitions(kind_index, level);
        if (table_index != 0)
            variant = random_below(table_index) - 1;
        else
            return 0;
    }
    definition = definitions + variant;

    pack_leader = current_creature = 0;
    for (remaining_copies =
             (definition->flags & CLASS_EXTRA_COPY_MASK) >>
                 CLASS_EXTRA_COPY_SHIFT;
         remaining_copies >= 0; --remaining_copies) {
        current_creature = allocate_creature_record();
        if (pack_leader == 0) {
            pack_leader = current_creature;
            current_creature->leader = 0;
            current_creature->next = 0;
            current_creature->previous = 0;
        } else {
            current_creature->next = pack_leader->next;
            current_creature->previous = pack_leader;
            current_creature->next->previous = current_creature;
            pack_leader->next = current_creature;
        }

        current_creature->modes =
            definition->modes & QMAJIK_CLEAR_BYTE_BIT_2_MASK;
        ((unsigned int far *)&current_creature->effects)[1] = 0;
        ((unsigned int far *)&current_creature->effects)[0] = 0;
        current_creature->kind_index = (unsigned char)kind_index;
        current_creature->variant = (unsigned char)variant;
        current_creature->quarry = 0;
        current_creature->glyph = definition->glyph;

        temperament_rank =
            (definition->flags & CLASS_TEMPERAMENT_RANK_MASK) >>
                CLASS_TEMPERAMENT_RANK_SHIFT;
        if (temperament_rank == CLASS_TIMID_TEMPERAMENT_RANK) {
            temperament_rank = (unsigned char)
                (random_below(CLASS_TIMID_DISCARDED_ROLL) - 1);
            if (random_below(CLASS_TIMID_TEST_ROLL) <
                    CLASS_TIMID_TEST_LIMIT)
                current_creature->temperament = CLASS_TIMID_TEMPERAMENT;
            else
                current_creature->temperament = CLASS_WARY_TEMPERAMENT;
        } else {
            if (temperament_rank != CLASS_RANDOM_TEMPERAMENT_RANK)
                current_creature->temperament = temperament_rank;
            else
                current_creature->temperament = (unsigned char)
                    (random_below(CLASS_RANDOM_TEMPERAMENT_ROLL) - 1);
        }

        if (definition->form_name_indices != 0) {
            if (form < 0) {
                table_index = count_class_forms(definition, level);
                form = table_index == 0
                    ? 0
                    : random_below(table_index) - 1;
            }
            prepend_effect_record(current_creature, CLASS_FORM_EFFECT,
                                  0, form, 0, 0);
        }

        levelled_pace = CLASS_MINIMUM_LEVEL;
        if ((definition->traits & CLASS_LEVELLED_TRAIT) != 0) {
            if (current_creature->kind_index != CLASS_HERO_KIND_INDEX)
                current_creature->level = (unsigned char)
                    (random_below(CLASS_LEVEL_VARIATION_ROLL) + level - 1);
            else
                current_creature->level = (unsigned char)level;
            current_creature->level =
                current_creature->level > QMAJIK_FACTORY_MAXIMUM_LEVEL
                    ? QMAJIK_FACTORY_MAXIMUM_LEVEL
                    : current_creature->level;

            current_creature->armour =
                definition->armour +
                (definition->armour *
                 (current_creature->level / CLASS_LEVEL_SCALING_DIVISOR)) /
                    CLASS_DEFENCE_SCALING_DIVISOR;
            current_creature->shield =
                definition->shield +
                (definition->shield *
                 (current_creature->level / CLASS_LEVEL_SCALING_DIVISOR)) /
                    CLASS_DEFENCE_SCALING_DIVISOR;
            current_creature->stats->maximum_hit_points =
                roll_dice_total(definition->hit_dice_base,
                                definition->hit_dice_count +
                                    current_creature->level /
                                        CLASS_LEVEL_SCALING_DIVISOR,
                                definition->hit_dice_faces);
            current_creature->stats->hit_points =
                current_creature->stats->maximum_hit_points;
            current_creature->stats->experience = definition->experience;

            if (current_creature->kind_index != CLASS_HERO_KIND_INDEX) {
                levelled_pace = definition->pace -
                    current_creature->level / CLASS_LEVEL_SCALING_DIVISOR;
                current_creature->stats->pace =
                    levelled_pace < CLASS_MINIMUM_LEVEL
                        ? CLASS_MINIMUM_LEVEL
                        : (unsigned char)levelled_pace;
            } else {
                current_creature->stats->experience =
                    definition->experience + current_creature->level *
                        CLASS_HERO_EXPERIENCE_PER_LEVEL;
                if (current_creature->level > CLASS_HERO_FIRST_POWER_LEVEL)
                    prepend_effect_record(
                        current_creature, CLASS_HERO_FIRST_POWER_EFFECT, 0,
                        current_creature->level, 0, 0);
                if (current_creature->level > CLASS_HERO_SEE_HIDDEN_LEVEL)
                    current_creature->state_flags |=
                        QMAJIK_CREATURE_SEES_HIDDEN;
                if (current_creature->level > CLASS_HERO_SECOND_POWER_LEVEL)
                    prepend_effect_record(
                        current_creature, CLASS_HERO_SECOND_POWER_EFFECT, 0,
                        current_creature->level, 0, 0);
                if (current_creature->level > CLASS_HERO_THIRD_POWER_LEVEL)
                    prepend_effect_record(
                        current_creature, CLASS_HERO_THIRD_POWER_EFFECT, 0,
                        current_creature->level, 0, 0);

                if (current_generation_level < CLASS_SHALLOW_DEPTH_LIMIT)
                    current_creature->stats->pace = definition->pace;
                else if (current_generation_level < CLASS_MIDDLE_DEPTH_LIMIT)
                    current_creature->stats->pace = (unsigned char)
                        (random_below(CLASS_SHALLOW_PACE_ROLL) +
                         CLASS_SHALLOW_PACE_BASE);
                else if (current_generation_level < CLASS_DEEP_DEPTH_LIMIT)
                    current_creature->stats->pace = (unsigned char)
                        (random_below(CLASS_MIDDLE_PACE_ROLL) +
                         CLASS_MIDDLE_PACE_BASE);
                else
                    current_creature->stats->pace = (unsigned char)
                        random_below(CLASS_DEEP_PACE_ROLL);
            }

            current_creature->stats->working_pace =
                current_creature->stats->pace;
            current_creature->stats->stealth =
                definition->stealth_base + current_creature->level;
            current_creature->stats->armour_base =
                definition->armour_base;
            current_creature->stats->base_stats[CLASS_STAT_STRENGTH] =
                definition->strength + current_creature->level /
                    CLASS_STAT_SCALING_DIVISOR;
            current_creature->stats->base_stats[CLASS_STAT_AGILITY] =
                definition->agility + current_creature->level /
                    CLASS_STAT_SCALING_DIVISOR;
            current_creature->stats->base_stats[CLASS_STAT_CONSTITUTION] =
                definition->constitution + current_creature->level /
                    CLASS_STAT_SCALING_DIVISOR;
            current_creature->stats->base_stats[CLASS_STAT_INTELLIGENCE] =
                definition->intelligence + current_creature->level /
                    CLASS_STAT_SCALING_DIVISOR;
            current_creature->stats->base_stats[CLASS_STAT_WISDOM] =
                definition->wisdom + current_creature->level /
                    CLASS_STAT_SCALING_DIVISOR;
            current_creature->stats->base_stats[CLASS_STAT_CHARISMA] =
                definition->charisma + current_creature->level /
                    CLASS_STAT_SCALING_DIVISOR;
            current_creature->stats->to_hit =
                definition->to_hit + current_creature->level;
            current_creature->stats->damage =
                definition->damage + current_creature->level /
                    CLASS_STAT_SCALING_DIVISOR;
        } else {
            current_creature->level = (unsigned char)
                (random_below(CLASS_NONLEVELLED_LEVEL_ROLL) +
                 definition->base_level - 1);
            current_creature->level =
                current_creature->level > QMAJIK_FACTORY_MAXIMUM_LEVEL
                    ? QMAJIK_FACTORY_MAXIMUM_LEVEL
                    : current_creature->level;
            current_creature->armour = definition->armour;
            current_creature->shield = definition->shield;
            current_creature->stats->maximum_hit_points =
                roll_dice_total(definition->hit_dice_base,
                                definition->hit_dice_count,
                                definition->hit_dice_faces);
            current_creature->stats->hit_points =
                current_creature->stats->maximum_hit_points;
            current_creature->stats->experience = definition->experience;
            current_creature->stats->pace = definition->pace;
            current_creature->stats->working_pace =
                current_creature->stats->pace;
            current_creature->stats->stealth = definition->stealth_base;
            current_creature->stats->armour_base =
                definition->armour_base;
            current_creature->stats->base_stats[CLASS_STAT_STRENGTH] =
                definition->strength;
            current_creature->stats->base_stats[CLASS_STAT_AGILITY] =
                definition->agility;
            current_creature->stats->base_stats[CLASS_STAT_CONSTITUTION] =
                definition->constitution;
            current_creature->stats->base_stats[CLASS_STAT_INTELLIGENCE] =
                definition->intelligence;
            current_creature->stats->base_stats[CLASS_STAT_WISDOM] =
                definition->wisdom;
            current_creature->stats->base_stats[CLASS_STAT_CHARISMA] =
                definition->charisma;
            current_creature->stats->to_hit =
                definition->to_hit;
            current_creature->stats->damage =
                definition->damage;
        }

        current_creature->stats->working_stats[CLASS_STAT_STRENGTH] =
            current_creature->stats->base_stats[CLASS_STAT_STRENGTH];
        current_creature->stats->working_stats[CLASS_STAT_AGILITY] =
            current_creature->stats->base_stats[CLASS_STAT_AGILITY];
        current_creature->stats->working_stats[CLASS_STAT_CONSTITUTION] =
            current_creature->stats->base_stats[CLASS_STAT_CONSTITUTION];
        current_creature->stats->working_stats[CLASS_STAT_INTELLIGENCE] =
            current_creature->stats->base_stats[CLASS_STAT_INTELLIGENCE];
        current_creature->stats->working_stats[CLASS_STAT_WISDOM] =
            current_creature->stats->base_stats[CLASS_STAT_WISDOM];
        current_creature->stats->working_stats[CLASS_STAT_CHARISMA] =
            current_creature->stats->base_stats[CLASS_STAT_CHARISMA];

        current_creature->stats->maximum_mana = (unsigned char)
            roll_dice_total(CLASS_MORALE_BASE, level,
                            CLASS_MORALE_DIE_FACES);
        current_creature->stats->mana =
            current_creature->stats->maximum_mana;

        if ((definition->traits & CLASS_EQUIPPED_TRAIT) != 0) {
            current_creature->equipment_slots = allocate_equipment_slots();
            initialize_creature_extras(current_creature, level);
        }

        grant_bit = CLASS_FIRST_GRANT_BIT;
        for (table_index = 0; table_index < CLASS_GRANT_TABLE_BITS;
             ++table_index) {
            if ((definition->grant_flags[0] & grant_bit) != 0)
                add_class_attribute(current_creature,
                                    first_attribute_table + table_index,
                                    current_creature->level);
            grant_bit <<= 1;
        }

        grant_bit = CLASS_FIRST_GRANT_BIT;
        for (table_index = 0; table_index < CLASS_GRANT_TABLE_BITS;
             ++table_index) {
            if ((definition->grant_flags[1] & grant_bit) != 0)
                add_class_attribute(current_creature,
                                    second_attribute_table + table_index,
                                    current_creature->level);
            grant_bit <<= 1;
        }

        grant_bit = CLASS_FIRST_GRANT_BIT;
        for (table_index = 0; table_index < CLASS_GRANT_TABLE_BITS;
             ++table_index) {
            if ((definition->grant_flags[2] & grant_bit) != 0) {
                if (grant_bit == CLASS_THIRD_GRANT_SEES_HIDDEN)
                    current_creature->state_flags |=
                        QMAJIK_CREATURE_SEES_HIDDEN;
                else if (grant_bit == CLASS_THIRD_GRANT_HIDDEN)
                    current_creature->state_flags |= QMAJIK_CREATURE_HIDDEN;
                else
                    add_class_attribute(current_creature,
                                        third_attribute_table + table_index,
                                        current_creature->level);
            }
            grant_bit <<= 1;
        }

        grant_bit = CLASS_FIRST_GRANT_BIT;
        for (table_index = 0; table_index < CLASS_GRANT_TABLE_BITS;
             ++table_index) {
            if ((definition->grant_flags[3] & grant_bit) != 0) {
                if (grant_bit != CLASS_FOURTH_GRANT_THROUGH_WALLS)
                    add_class_attribute(current_creature,
                                        fourth_attribute_table + table_index,
                                        current_creature->level);
                else
                    current_creature->state_flags |=
                        QMAJIK_CREATURE_SEES_THROUGH_WALLS;
            }
            grant_bit <<= 1;
        }

        grant_bit = CLASS_FIRST_GRANT_BIT;
        for (table_index = 0; table_index < CLASS_GRANT_TABLE_BITS;
             ++table_index) {
            if ((definition->grant_flags[4] & grant_bit) != 0)
                add_class_attribute(current_creature,
                                    fifth_attribute_table + table_index,
                                    current_creature->level);
            grant_bit <<= 1;
        }

        grant_bit = CLASS_FIRST_GRANT_BIT;
        for (table_index = 0; table_index < CLASS_GRANT_TABLE_BITS;
             ++table_index) {
            if ((definition->grant_flags[5] & grant_bit) != 0)
                add_class_attribute(current_creature,
                                    sixth_attribute_table + table_index,
                                    current_creature->level);
            grant_bit <<= 1;
        }

        grant_bit = CLASS_TRAIT_GRANT_FIRST_BIT;
        for (table_index = CLASS_TRAIT_GRANT_FIRST_INDEX;
             table_index < CLASS_GRANT_TABLE_BITS; ++table_index) {
            if (table_index != CLASS_TRAIT_GRANT_EXCLUDED_INDEX &&
                (definition->traits & grant_bit) != 0)
                add_class_attribute(current_creature,
                                    seventh_attribute_table + table_index,
                                    current_creature->level);
            grant_bit <<= 1;
        }

        grant_bit = CLASS_FIRST_GRANT_BIT;
        for (table_index = 0; table_index < CLASS_FLAGS_GRANT_BITS;
             ++table_index) {
            if ((definition->flags & grant_bit) != 0)
                add_class_attribute(current_creature,
                                    eighth_attribute_table + table_index,
                                    current_creature->level);
            grant_bit <<= 1;
        }
    }
    return pack_leader;
}
