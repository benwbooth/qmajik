#include "qapi.h"
#include "gstate.h"
/*
 * Byte-exact Turbo C recovery of MAJIK+0x0D5F5 (1D01:05E5).
 *
 * Builds the complete player-facing item name from linked status records,
 * material and class tables, identification state, bonuses, and charges.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum item_name_layout {
    ITEM_NAME_LEVEL_OFFSET = 8,
    ITEM_NAME_ACTOR_EFFECTS_OFFSET = 8,
    ITEM_NAME_FORM_OFFSET = 15,
    ITEM_NAME_FLAGS_OFFSET = 16,
    ITEM_NAME_VARIANT_OFFSET = 18,
    ITEM_NAME_CLASS_OFFSET = 19,
    ITEM_NAME_EFFECTS_OFFSET = 20,
    ITEM_NAME_ACTOR_LEVEL_OFFSET = 40,
    ITEM_NAME_ACTOR_STATE_OFFSET = 45,
    ITEM_NAME_EFFECT_TAG_OFFSET = 14,
    ITEM_NAME_EFFECT_MAGNITUDE_OFFSET = 18,
    ITEM_NAME_VARIANT_NAME_OFFSET = 5,
    ITEM_NAME_NUMBER_BUFFER_BYTES = 10,
    ITEM_NAME_DECIMAL_RADIX = 10
};

enum item_name_data_offset {
    ITEM_DISPLAY_NAME_OFFSET = 17130,
    ITEM_OVERRIDE_NAMES_OFFSET = 16954,
    ITEM_CLASS_GROUPS_OFFSET = 16775,
    ITEM_BURNING_TEXT_OFFSET = 20877,
    ITEM_SPACE_TEXT_OFFSET = 20886,
    ITEM_BUNCH_TEXT_OFFSET = 20888,
    ITEM_GROUP_TEXT_OFFSET = 20899,
    ITEM_PILE_TEXT_OFFSET = 20910,
    ITEM_BROKEN_TEXT_OFFSET = 20920,
    ITEM_SILVER_TEXT_OFFSET = 20928,
    ITEM_IRON_TEXT_OFFSET = 20936,
    ITEM_WOODEN_TEXT_OFFSET = 20942,
    ITEM_TIN_TEXT_OFFSET = 20950,
    ITEM_STEEL_TEXT_OFFSET = 20955,
    ITEM_POSITIVE_TEXT_OFFSET = 20962,
    ITEM_LEVEL_TEXT_OFFSET = 20965,
    ITEM_DECIMAL_FORMAT_OFFSET = 20968,
    ITEM_COMMA_TEXT_OFFSET = 20971,
    ITEM_OPEN_TEXT_OFFSET = 20973,
    ITEM_CLOSE_TEXT_OFFSET = 20875,
    ITEM_PLURAL_TEXT_OFFSET = 17729,
    ITEM_UNPAID_TEXT_OFFSET = 20976
};

enum item_name_effect_kind {
    ITEM_NAME_ADJECTIVE_EFFECT = 28,
    ITEM_NAME_SUFFIX_EFFECT = 45,
    ITEM_NAME_CORPSE_EFFECT = 141,
    ITEM_NAME_BROKEN_EFFECT = 142,
    ITEM_NAME_SECOND_OVERRIDE_EFFECT = 148,
    ITEM_NAME_FIRST_OVERRIDE_EFFECT = 149,
    ITEM_NAME_KNOWLEDGE_EFFECT = 168
};

enum item_name_material {
    ITEM_MATERIAL_TIN = 0,
    ITEM_MATERIAL_STEEL = 2,
    ITEM_MATERIAL_WOOD = 36,
    ITEM_MATERIAL_IRON = 46,
    ITEM_MATERIAL_SILVER = 54
};

enum item_name_rule {
    ITEM_QUANTITY_LABEL_ROLL = 60,
    ITEM_QUANTITY_LABEL_LIMIT = 21,
    ITEM_IDENTIFY_LEVEL_ADVANTAGE = 7
};

#define ITEM_NAME_BURNING_EFFECT (QMAJIK_MASTER_VARIANT_MARK | 18)


/* Hero pointer (game state +0x143) and the acting creature (+0x135). */
#define hero \
    (*(char far * far *)(QMAJIK_GAME_DATA_BASE + QMAJIK_HERO_POINTER_OFFSET))
#define acting_creature (*(char far * far *)(QMAJIK_GAME_DATA_BASE + QMAJIK_ACTIVE_ACTOR_OFFSET))

#ifdef QMAJIK_ITEM_DEFINITION_DATA_OWNER
#define item_display_name ((char far *)((char near *)&item_factory_data_base + ITEM_DISPLAY_NAME_OFFSET))
#define item_override_names_a ((char far * near *)((unsigned char near *)&item_factory_data_base + ITEM_OVERRIDE_NAMES_OFFSET))
#define item_override_names_b ((char far * near *)((unsigned char near *)&item_factory_data_base + ITEM_OVERRIDE_NAMES_OFFSET))
#define item_class_groups ((char far * near *)((unsigned char near *)&item_factory_data_base + ITEM_CLASS_GROUPS_OFFSET))
#else
char item_display_name[] = "";
char far *item_override_names_a[1];
char far *item_override_names_b[1];
char far *item_class_groups[1];
#endif
extern unsigned char master_variant_table_end;
/* Master variant table at 0x4_CA50 (stride 33); +0x05 of an entry is the
   far pointer to the property's display name. */
#define item_definitions ((char far *)(&master_variant_table_end - QMAJIK_MASTER_VARIANT_TABLE_BACK_OFFSET))

#ifdef QMAJIK_ITEM_DEFINITION_DATA_OWNER
#define burning_text ((char near *)&item_factory_data_base + ITEM_BURNING_TEXT_OFFSET)
#define space_text ((char near *)&item_factory_data_base + ITEM_SPACE_TEXT_OFFSET)
#define bunch_text ((char near *)&item_factory_data_base + ITEM_BUNCH_TEXT_OFFSET)
#define group_text ((char near *)&item_factory_data_base + ITEM_GROUP_TEXT_OFFSET)
#define pile_text ((char near *)&item_factory_data_base + ITEM_PILE_TEXT_OFFSET)
#define broken_text ((char near *)&item_factory_data_base + ITEM_BROKEN_TEXT_OFFSET)
#define silver_text ((char near *)&item_factory_data_base + ITEM_SILVER_TEXT_OFFSET)
#define iron_text ((char near *)&item_factory_data_base + ITEM_IRON_TEXT_OFFSET)
#define wooden_text ((char near *)&item_factory_data_base + ITEM_WOODEN_TEXT_OFFSET)
#define tin_text ((char near *)&item_factory_data_base + ITEM_TIN_TEXT_OFFSET)
#define steel_text ((char near *)&item_factory_data_base + ITEM_STEEL_TEXT_OFFSET)
#define positive_text ((char near *)&item_factory_data_base + ITEM_POSITIVE_TEXT_OFFSET)
#define level_text ((char near *)&item_factory_data_base + ITEM_LEVEL_TEXT_OFFSET)
#define comma_text ((char near *)&item_factory_data_base + ITEM_COMMA_TEXT_OFFSET)
#define open_text ((char near *)&item_factory_data_base + ITEM_OPEN_TEXT_OFFSET)
#define close_text ((char near *)&item_factory_data_base + ITEM_CLOSE_TEXT_OFFSET)
#define plural_text ((char near *)&item_factory_data_base + ITEM_PLURAL_TEXT_OFFSET)
#define unpaid_text ((char near *)&item_factory_data_base + ITEM_UNPAID_TEXT_OFFSET)
#define decimal_format ((char near *)&item_factory_data_base + ITEM_DECIMAL_FORMAT_OFFSET)
#else
char burning_text[] = " burning";
char space_text[] = " ";
char bunch_text[] = " bunch of ";
char group_text[] = " group of ";
char pile_text[] = " pile of ";
char broken_text[] = " broken";
char silver_text[] = " silver";
char iron_text[] = " iron";
char wooden_text[] = " wooden";
char tin_text[] = " tin";
char steel_text[] = " steel";
char positive_text[] = " +";
char level_text[] = " L";
char comma_text[] = ",";
char open_text[] = " (";
char close_text[] = ")";
char plural_text[] = "s";
char unpaid_text[] = "";
#define decimal_format "%d"
#endif

/* Compose the item's display name into the shared name buffer: burning
   state (kind 0x8012), full name overrides (0x95/0x94), quantity
   prefix (kind 10), broken state (0x8e), material (enchantment kind 4,
   magnitude 0x36 silver / 0x2e iron / 0x24 wooden / 0 tin / 2 steel),
   then - once identified (flag 2, granted by the hero's kind-0xa8
   knowledge effect or by the acting creature's level) and appraised
   (flag 8) - adjectives (kind 0x1c), corpse names (0x8d), power and
   to-hit/damage bonuses, "of X" suffixes (kind 0x2d) and charges
   (kind 12).  A confused hero (state bit 0x10 or a kind-0x89 effect)
   sees the name scrambled. */
char far *format_item_display_name(char far *item)
{
    char far *number_text;
    char number[ITEM_NAME_NUMBER_BUFFER_BYTES];
    char far *descriptor;
    char far *kind_entry;
    char far *record;
    int item_level;
    char of_text[] = " of";
    register int plural;
    register int total;

    plural = total = 0;
    item_display_name[0] = 0;

    if ((record = find_record_by_kind(QMAJIK_FAR_AT(item, ITEM_NAME_EFFECTS_OFFSET),
                                      ITEM_NAME_BURNING_EFFECT)) != 0)
        strcat(item_display_name, burning_text);

    if ((record = find_record_by_kind(QMAJIK_FAR_AT(item, ITEM_NAME_EFFECTS_OFFSET),
                                      ITEM_NAME_FIRST_OVERRIDE_EFFECT)) != 0) {
        strcat(item_display_name, space_text);
        strcat(item_display_name,
               item_override_names_a[
                   QMAJIK_WORD_AT(record, ITEM_NAME_EFFECT_MAGNITUDE_OFFSET)]);
        goto return_name;
    }

    /* a quantity effect above one prefixes "bunch/group/pile of N" */
    record = find_record_by_kind(QMAJIK_FAR_AT(item, ITEM_NAME_EFFECTS_OFFSET),
                                 QMAJIK_EFFECT_QUANTITY);
    if (record != 0 &&
        QMAJIK_WORD_AT(record, ITEM_NAME_EFFECT_MAGNITUDE_OFFSET) != 1) {
        if (random_below(ITEM_QUANTITY_LABEL_ROLL) <
                ITEM_QUANTITY_LABEL_LIMIT)
            strcat(item_display_name, bunch_text);
        else if (random_below(ITEM_QUANTITY_LABEL_ROLL) <
                     ITEM_QUANTITY_LABEL_LIMIT)
            strcat(item_display_name, group_text);
        else
            strcat(item_display_name, pile_text);
        number_text = itoa(
            QMAJIK_WORD_AT(record, ITEM_NAME_EFFECT_MAGNITUDE_OFFSET), number,
            ITEM_NAME_DECIMAL_RADIX);
        strcat(item_display_name, number_text);
        total = strlen(item_display_name);
        plural = 1;
    }

    if ((record = find_record_by_kind(QMAJIK_FAR_AT(item, ITEM_NAME_EFFECTS_OFFSET),
                                      ITEM_NAME_SECOND_OVERRIDE_EFFECT)) != 0) {
        number_text = item_override_names_b[
            QMAJIK_WORD_AT(record, ITEM_NAME_EFFECT_MAGNITUDE_OFFSET)];
        strcat(item_display_name, number_text);
        goto return_name;
    }

    if ((record = find_record_by_kind(QMAJIK_FAR_AT(item, ITEM_NAME_EFFECTS_OFFSET),
                                      ITEM_NAME_BROKEN_EFFECT)) != 0)
        strcat(item_display_name, broken_text);

    if ((record = find_record_by_kind(QMAJIK_FAR_AT(item, ITEM_NAME_EFFECTS_OFFSET),
                                      QMAJIK_EFFECT_ENCHANTMENT)) != 0) {
        switch (QMAJIK_WORD_AT(record, ITEM_NAME_EFFECT_MAGNITUDE_OFFSET)) {
        case ITEM_MATERIAL_SILVER:
            strcat(item_display_name, silver_text); break;
        case ITEM_MATERIAL_IRON:
            strcat(item_display_name, iron_text); break;
        case ITEM_MATERIAL_WOOD:
            strcat(item_display_name, wooden_text); break;
        case ITEM_MATERIAL_TIN:
            strcat(item_display_name, tin_text); break;
        case ITEM_MATERIAL_STEEL:
            strcat(item_display_name, steel_text); break;
        }
    }

    /* knowledge (kind 0xa8) at or above the item's level identifies it,
       as does an acting creature seven or more levels above it */
    if ((record = find_record_by_kind(QMAJIK_FAR_AT(hero,
                                             ITEM_NAME_ACTOR_EFFECTS_OFFSET),
                                      ITEM_NAME_KNOWLEDGE_EFFECT)) != 0 &&
        QMAJIK_WORD_AT(record, ITEM_NAME_EFFECT_MAGNITUDE_OFFSET) >=
            QMAJIK_WORD_AT(item, ITEM_NAME_LEVEL_OFFSET))
        QMAJIK_WORD_AT(item, ITEM_NAME_FLAGS_OFFSET) |= QMAJIK_ITEM_IDENTIFIED;
    if ((int)QMAJIK_BYTE_AT(acting_creature, ITEM_NAME_ACTOR_LEVEL_OFFSET) -
            ITEM_IDENTIFY_LEVEL_ADVANTAGE >
            QMAJIK_WORD_AT(item, ITEM_NAME_LEVEL_OFFSET))
        QMAJIK_WORD_AT(item, ITEM_NAME_FLAGS_OFFSET) |= QMAJIK_ITEM_IDENTIFIED;

    if ((QMAJIK_WORD_AT(item, ITEM_NAME_FLAGS_OFFSET) & QMAJIK_ITEM_IDENTIFIED) != 0 &&
        (QMAJIK_WORD_AT(item, ITEM_NAME_FLAGS_OFFSET) & QMAJIK_ITEM_APPRAISED) != 0) {
        /* adjective effects (kind 0x1c) name through the master table */
        record = find_record_by_kind(QMAJIK_FAR_AT(item, ITEM_NAME_EFFECTS_OFFSET),
                                     ITEM_NAME_ADJECTIVE_EFFECT);
        while (record != 0) {
            number_text = QMAJIK_FAR_AT(item_definitions +
                                     (unsigned)QMAJIK_WORD_AT(
                                         record, ITEM_NAME_EFFECT_TAG_OFFSET) *
                                         QMAJIK_ITEM_VARIANT_BYTES,
                                 ITEM_NAME_VARIANT_NAME_OFFSET);
            strcat(item_display_name, number_text);
            record = QMAJIK_FAR_AT(record, 0);
            if (record != 0)
                record = find_record_by_kind(record,
                                             ITEM_NAME_ADJECTIVE_EFFECT);
        }

        if ((record = find_record_by_kind(QMAJIK_FAR_AT(item, ITEM_NAME_EFFECTS_OFFSET),
                                          ITEM_NAME_CORPSE_EFFECT)) != 0) {
            number_text = format_corpse_name(item, record);
            strcat(item_display_name, space_text);
            strcat(item_display_name, number_text);
        } else {
            /* base name from the variant descriptor: class table entry
               (11 bytes a kind) -> descriptor (33 bytes a variant) */
            kind_entry = item_class_groups[QMAJIK_BYTE_AT(item,
                                                    ITEM_NAME_CLASS_OFFSET)] +
                    (unsigned)QMAJIK_BYTE_AT(item, ITEM_NAME_VARIANT_OFFSET) *
                        QMAJIK_ITEM_KIND_BYTES;
            descriptor = QMAJIK_FAR_AT(kind_entry, ITEM_NAME_VARIANT_NAME_OFFSET) +
                         (unsigned)QMAJIK_BYTE_AT(item, ITEM_NAME_FORM_OFFSET) *
                             QMAJIK_ITEM_VARIANT_BYTES;
            strcat(item_display_name, space_text);
            strcat(item_display_name, QMAJIK_FAR_AT(descriptor, 0));
        }
        if (plural)
            strcat(item_display_name, plural_text);

        /* flag 0x200: sum the power effects (kind 0x9b) into one bonus */
        if ((QMAJIK_WORD_AT(item, ITEM_NAME_FLAGS_OFFSET) &
                QMAJIK_ITEM_CURSED) != 0) {
            total = 0;
            record = find_record_by_kind(QMAJIK_FAR_AT(item,
                                                 ITEM_NAME_EFFECTS_OFFSET),
                                         QMAJIK_EFFECT_POWER_BONUS);
            while (record != 0) {
                total += QMAJIK_WORD_AT(record, ITEM_NAME_EFFECT_MAGNITUDE_OFFSET);
                record = find_record_by_kind(QMAJIK_FAR_AT(record, 0),
                                             QMAJIK_EFFECT_POWER_BONUS);
            }
            if (total >= 0)
                strcat(item_display_name, positive_text);
            else
                strcat(item_display_name, space_text);
            number_text = itoa(total, number, ITEM_NAME_DECIMAL_RADIX);
            strcat(item_display_name, number_text);
        }

        /* flag 0x100: sum the to-hit (tag 0x408) and damage (tag 0x409)
           bonuses separately */
        if ((QMAJIK_WORD_AT(item, ITEM_NAME_FLAGS_OFFSET) &
                QMAJIK_ITEM_BLESSED) != 0) {
            total = 0;
            record = find_record_by_tag(QMAJIK_FAR_AT(item,
                                                ITEM_NAME_EFFECTS_OFFSET),
                                        QMAJIK_TAG_TO_HIT_BONUS);
            while (record != 0) {
                total += QMAJIK_WORD_AT(record, ITEM_NAME_EFFECT_MAGNITUDE_OFFSET);
                record = find_record_by_tag(QMAJIK_FAR_AT(record, 0), QMAJIK_TAG_TO_HIT_BONUS);
            }
            if (total >= 0)
                strcat(item_display_name, positive_text);
            else
                strcat(item_display_name, space_text);
            number_text = itoa(total, number, ITEM_NAME_DECIMAL_RADIX);
            strcat(item_display_name, number_text);

            total = 0;
            record = find_record_by_tag(QMAJIK_FAR_AT(item,
                                                ITEM_NAME_EFFECTS_OFFSET),
                                        QMAJIK_TAG_DAMAGE_BONUS);
            while (record != 0) {
                total += QMAJIK_WORD_AT(record, ITEM_NAME_EFFECT_MAGNITUDE_OFFSET);
                record = find_record_by_tag(QMAJIK_FAR_AT(record, 0), QMAJIK_TAG_DAMAGE_BONUS);
            }
            if (total >= 0)
                strcat(item_display_name, positive_text);
            else
                strcat(item_display_name, space_text);
            number_text = itoa(total, number, ITEM_NAME_DECIMAL_RADIX);
            strcat(item_display_name, number_text);
        }

        /* "of X, Y" suffixes from kind-0x2d effects; the first one also
           prints the item's level as " L%d" */
        record = find_record_by_kind(QMAJIK_FAR_AT(item, ITEM_NAME_EFFECTS_OFFSET),
                                     ITEM_NAME_SUFFIX_EFFECT);
        total = 1;
        while (record != 0) {
            if (total) {
                strcat(item_display_name, of_text);
                total = 0;
                if (record != 0) {
                    strcat(item_display_name, level_text);
                    item_level = QMAJIK_WORD_AT(item, ITEM_NAME_LEVEL_OFFSET);
                    sprintf(number, decimal_format, item_level);
                    strcat(item_display_name, number);
                }
            } else {
                strcat(item_display_name, comma_text);
            }
            strcat(item_display_name,
                   QMAJIK_FAR_AT(item_definitions +
                              (unsigned)QMAJIK_WORD_AT(
                                  record, ITEM_NAME_EFFECT_TAG_OFFSET) *
                                  QMAJIK_ITEM_VARIANT_BYTES,
                          ITEM_NAME_VARIANT_NAME_OFFSET));
            record = QMAJIK_FAR_AT(record, 0);
            if (record != 0)
                record = find_record_by_kind(record, ITEM_NAME_SUFFIX_EFFECT);
        }

        /* charges (kind 12) print as " (N)" */
        if ((record = find_record_by_kind(QMAJIK_FAR_AT(item, ITEM_NAME_EFFECTS_OFFSET),
                                          QMAJIK_EFFECT_ITEM_CHARGES)) != 0) {
            strcat(item_display_name, open_text);
            number_text = itoa(
                QMAJIK_WORD_AT(record, ITEM_NAME_EFFECT_MAGNITUDE_OFFSET), number,
                ITEM_NAME_DECIMAL_RADIX);
            strcat(item_display_name, number_text);
            strcat(item_display_name, close_text);
        }
    } else {
        kind_entry = item_class_groups[QMAJIK_BYTE_AT(item, ITEM_NAME_CLASS_OFFSET)] +
                (unsigned)QMAJIK_BYTE_AT(item, ITEM_NAME_VARIANT_OFFSET) *
                    QMAJIK_ITEM_KIND_BYTES;
        descriptor = QMAJIK_FAR_AT(kind_entry, ITEM_NAME_VARIANT_NAME_OFFSET) +
                     (unsigned)QMAJIK_BYTE_AT(item, ITEM_NAME_FORM_OFFSET) *
                         QMAJIK_ITEM_VARIANT_BYTES;
        number_text = QMAJIK_FAR_AT(descriptor, 0);
        strcat(item_display_name, space_text);
        strcat(item_display_name, number_text);
        if (plural)
            strcat(item_display_name, plural_text);
    }

    if ((QMAJIK_WORD_AT(item, ITEM_NAME_FLAGS_OFFSET) &
            QMAJIK_ITEM_SHOP_STOCK) != 0)
        strcat(item_display_name, unpaid_text);

    if ((QMAJIK_BYTE_AT(hero, ITEM_NAME_ACTOR_STATE_OFFSET) &
            QMAJIK_CREATURE_CONFUSED) != 0 ||
        find_record_by_kind(QMAJIK_FAR_AT(hero, ITEM_NAME_ACTOR_EFFECTS_OFFSET),
                            QMAJIK_EFFECT_CONFUSION) != 0)
        randomize_text(item_display_name);

return_name:
    return item_display_name;
}


#undef item_definitions
#undef acting_creature
#undef hero
