#include "qapi.h"
#include "actors.h"
/* Creature equipment and innate effects recovered from MAJIK.EXE. */

enum creature_extra_rule {
    CREATURE_SPECIAL_GRANT_OFFSET = 13464,
    CREATURE_SPECIAL_WEAPON_ROLL_FACES = 20,
    CREATURE_SPECIAL_WEAPON_ROLL_UNDER = 11,
    CREATURE_PREFERRED_CLASS_DIVISOR = 5,
    CREATURE_PREFERRED_CLASS_BASE = 1,
    CREATURE_PREFERRED_ITEM_CLASS = 2,
    CREATURE_COMMON_ITEM_CLASS = 5,
    CREATURE_SPECIAL_WEAPON_KIND = 8,
    CREATURE_GENERAL_WEAPON_ROLL_UNDER = 51,
    CREATURE_LIBRARY_LEVEL_DIVISOR = 3,
    CREATURE_LIBRARY_MINIMUM_LEVEL = 1
};

/* Thirty-three-byte item variant descriptor (catalog section 7); only
   the categories word at +0x1d is read here. */
/* Eleven-byte item kind entry (catalog section 7). */
#ifdef QMAJIK_BESTIARY_DATA_OWNER
#define creature_definition_groups (*(qmajik_actor_kind near (*)[1])((unsigned char near *)&bestiary_data + 12612))
#else
qmajik_actor_kind creature_definition_groups[1];
#endif
#ifdef QMAJIK_ITEM_DEFINITION_DATA_EXTERNAL
#define item_class_groups ((qmajik_item_kind far * far *)((unsigned char far *)&item_definition_data + 16765))
#else
extern qmajik_item_kind far *item_class_groups[];
#endif
#ifndef __clang__
extern int random_below(int upper);
#endif
#ifndef __clang__
extern void far *manufacture_item();
#endif
#ifndef __clang__
extern int insert_inventory_chain();
#endif
#ifndef __clang__
extern void far *manufacture_spell_library(int kind, int amount);
#endif
#ifndef QMAJIK_ACTOR_TRANSLATION_UNIT
#ifndef __clang__
extern void add_creature_definition_effect(
    qmajik_actor far *creature, char far *definition, int level);
#endif
#endif

/* Six bytes at bestiary_data+13464 - entry 1 of the seventh grant table - used
   as the effect template for trait-2 creatures ("crow feather" in the
   stand-alone fallback). */
#ifdef QMAJIK_BESTIARY_DATA_OWNER
#define special_definition \
    ((char near *)&bestiary_data + CREATURE_SPECIAL_GRANT_OFFSET)
#else
static char special_definition[] = "crow feather";
#endif

/* Outfits a fresh creature from its template's traits.  Trait bit 2
   attaches the special grant above and, 11 times in 20, hands it a
   class-2 (or usually class-5) weapon-slot item.  Otherwise a coin flip
   arms it the same way, mirroring the item into the off-hand slot when
   its descriptor's category bit 0x800 says it fills both hands.  Item
   class 2 is picked over 5 with chance level/5+1 in 100.  Trait bits 8
   and 0x10 chain a generated party of kind 1 or 2 (level/3+1 strong)
   onto the creature. */
int initialize_creature_extras(qmajik_actor far *creature,
                               int level)
{
    qmajik_item far *item;
    qmajik_actor_template far *definition;
    qmajik_item_variant far *descriptor;

    definition = creature_definition_groups[creature->kind_index]
                     .variants;
    definition += creature->variant;

    if ((definition->traits & QMAJIK_ACTOR_TRAIT_SPECIAL_EQUIPMENT) != 0) {
        add_creature_definition_effect(creature, special_definition, level);
        if (random_below(CREATURE_SPECIAL_WEAPON_ROLL_FACES) <
            CREATURE_SPECIAL_WEAPON_ROLL_UNDER) {
            if (random_below(QMAJIK_PERCENT_SCALE) <
                level / CREATURE_PREFERRED_CLASS_DIVISOR +
                    CREATURE_PREFERRED_CLASS_BASE)
                item = manufacture_item(
                    CREATURE_PREFERRED_ITEM_CLASS,
                    CREATURE_SPECIAL_WEAPON_KIND, QMAJIK_RANDOM_CHOICE,
                    level, QMAJIK_RANDOM_CHOICE, QMAJIK_RANDOM_CHOICE);
            else
                item = manufacture_item(
                    CREATURE_COMMON_ITEM_CLASS, CREATURE_SPECIAL_WEAPON_KIND,
                    QMAJIK_RANDOM_CHOICE, level, QMAJIK_RANDOM_CHOICE,
                    QMAJIK_RANDOM_CHOICE);
            if (item == 0)
                return 0;
            creature->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] = item;
            return 0;
        }
    }

    if (random_below(QMAJIK_PERCENT_SCALE) <
        CREATURE_GENERAL_WEAPON_ROLL_UNDER) {
        if (random_below(QMAJIK_PERCENT_SCALE) <
            level / CREATURE_PREFERRED_CLASS_DIVISOR +
                CREATURE_PREFERRED_CLASS_BASE)
            item = manufacture_item(
                CREATURE_PREFERRED_ITEM_CLASS, QMAJIK_RANDOM_CHOICE,
                QMAJIK_RANDOM_CHOICE, level, QMAJIK_RANDOM_CHOICE,
                QMAJIK_RANDOM_CHOICE);
        else
            item = manufacture_item(
                CREATURE_COMMON_ITEM_CLASS, QMAJIK_RANDOM_CHOICE,
                QMAJIK_RANDOM_CHOICE, level, QMAJIK_RANDOM_CHOICE,
                QMAJIK_RANDOM_CHOICE);
        if (item != 0) {
            descriptor = item_class_groups[item->item_class][item->kind]
                             .variants;
            descriptor = descriptor + item->variant;
            creature->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] = item;
            if ((descriptor->categories & QMAJIK_CATEGORY_TWO_HANDED) != 0)
                creature->equipment_slots[QMAJIK_LEFT_HAND_SLOT] = item;
        }
    }

    if ((definition->traits & QMAJIK_ACTOR_TRAIT_DIVINE_LIBRARY) != 0) {
        item = manufacture_spell_library(
            QMAJIK_SPELLBOOK_DIVINE,
            level / CREATURE_LIBRARY_LEVEL_DIVISOR +
                CREATURE_LIBRARY_MINIMUM_LEVEL);
        insert_inventory_chain(creature, item);
        creature->level = (unsigned char)level;
    }
    if ((definition->traits & QMAJIK_ACTOR_TRAIT_ARCANE_LIBRARY) != 0) {
        item = manufacture_spell_library(
            QMAJIK_SPELLBOOK_ARCANE,
            level / CREATURE_LIBRARY_LEVEL_DIVISOR +
                CREATURE_LIBRARY_MINIMUM_LEVEL);
        insert_inventory_chain(creature, item);
        creature->level = (unsigned char)level;
    }
    return 0;
}
