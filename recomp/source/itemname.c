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

typedef unsigned char byte;

#define BYTE_AT(pointer, offset) \
    (*(byte far *)((char far *)(pointer) + (offset)))
#define WORD_AT(pointer, offset) \
    (*(int far *)((char far *)(pointer) + (offset)))
#define FAR_AT(pointer, offset) \
    (*(char far * far *)((char far *)(pointer) + (offset)))

/* Hero pointer (game state +0x143) and the acting creature (+0x135). */
#define hero \
    (*(char far * far *)(QMAJIK_GAME_DATA_BASE + 323U))
#define acting_creature (*(char far * far *)(QMAJIK_GAME_DATA_BASE + 309U))

#ifdef QMAJIK_NATIVE_DATA_C0D
#define item_display_name ((char far *)((char near *)&nd003 + 17130))
#define item_override_names_a ((char far * near *)((unsigned char near *)&nd003 + 16954))
#define item_override_names_b ((char far * near *)((unsigned char near *)&nd003 + 16954))
#define item_class_groups ((char far * near *)((unsigned char near *)&nd003 + 16775))
#else
char item_display_name[] = "";
char far *item_override_names_a[1];
char far *item_override_names_b[1];
char far *item_class_groups[1];
#endif
extern unsigned char type_data_tail;
/* Master variant table at 0x4_CA50 (stride 33); +0x05 of an entry is the
   far pointer to the property's display name. */
#define item_definitions ((char far *)(&type_data_tail - 4257U))

#ifdef QMAJIK_NATIVE_DATA_C0D
#define burning_text ((char near *)&nd003 + 20877)
#define space_text ((char near *)&nd003 + 20886)
#define bunch_text ((char near *)&nd003 + 20888)
#define group_text ((char near *)&nd003 + 20899)
#define pile_text ((char near *)&nd003 + 20910)
#define broken_text ((char near *)&nd003 + 20920)
#define silver_text ((char near *)&nd003 + 20928)
#define iron_text ((char near *)&nd003 + 20936)
#define wooden_text ((char near *)&nd003 + 20942)
#define tin_text ((char near *)&nd003 + 20950)
#define steel_text ((char near *)&nd003 + 20955)
#define positive_text ((char near *)&nd003 + 20962)
#define level_text ((char near *)&nd003 + 20965)
#define comma_text ((char near *)&nd003 + 20971)
#define open_text ((char near *)&nd003 + 20973)
#define close_text ((char near *)&nd003 + 20875)
#define plural_text ((char near *)&nd003 + 17729)
#define unpaid_text ((char near *)&nd003 + 20976)
#define decimal_format ((char near *)&nd003 + 20968)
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
    char number[10];
    char far *descriptor;
    char far *kind_entry;
    char far *record;
    int value;
    char of_text[] = " of";
    register int plural;
    register int total;

    plural = total = 0;
    item_display_name[0] = 0;

    if ((record = find_record_by_key_8(FAR_AT(item, 0x14), 0x8012)) != 0)
        strcat(item_display_name, burning_text);

    if ((record = find_record_by_key_8(FAR_AT(item, 0x14), 0x95)) != 0) {
        strcat(item_display_name, space_text);
        strcat(item_display_name,
               item_override_names_a[WORD_AT(record, 0x12)]);
        goto return_name;
    }

    /* a quantity effect above one prefixes "bunch/group/pile of N" */
    record = find_record_by_key_8(FAR_AT(item, 0x14), 10);
    if (record != 0 && WORD_AT(record, 0x12) != 1) {
        if (random_below(60) < 21)
            strcat(item_display_name, bunch_text);
        else if (random_below(60) < 21)
            strcat(item_display_name, group_text);
        else
            strcat(item_display_name, pile_text);
        number_text = itoa(WORD_AT(record, 0x12), number, 10);
        strcat(item_display_name, number_text);
        total = strlen(item_display_name);
        plural = 1;
    }

    if ((record = find_record_by_key_8(FAR_AT(item, 0x14), 0x94)) != 0) {
        number_text = item_override_names_b[WORD_AT(record, 0x12)];
        strcat(item_display_name, number_text);
        goto return_name;
    }

    if ((record = find_record_by_key_8(FAR_AT(item, 0x14), 0x8e)) != 0)
        strcat(item_display_name, broken_text);

    if ((record = find_record_by_key_8(FAR_AT(item, 0x14), 4)) != 0) {
        switch (WORD_AT(record, 0x12)) {
        case 0x36: strcat(item_display_name, silver_text); break;
        case 0x2e: strcat(item_display_name, iron_text); break;
        case 0x24: strcat(item_display_name, wooden_text); break;
        case 0: strcat(item_display_name, tin_text); break;
        case 2: strcat(item_display_name, steel_text); break;
        }
    }

    /* knowledge (kind 0xa8) at or above the item's level identifies it,
       as does an acting creature seven or more levels above it */
    if ((record = find_record_by_key_8(FAR_AT(hero, 8), 0xa8)) != 0 &&
        WORD_AT(record, 0x12) >= WORD_AT(item, 8))
        WORD_AT(item, 0x10) |= 2;
    if ((int)BYTE_AT(acting_creature, 0x28) - 7 > WORD_AT(item, 8))
        WORD_AT(item, 0x10) |= 2;

    if ((WORD_AT(item, 0x10) & 2) != 0 &&
        (WORD_AT(item, 0x10) & 8) != 0) {
        /* adjective effects (kind 0x1c) name through the master table */
        record = find_record_by_key_8(FAR_AT(item, 0x14), 0x1c);
        while (record != 0) {
            number_text = FAR_AT(item_definitions +
                                     (unsigned)WORD_AT(record, 0x0e) * 33U,
                                 5);
            strcat(item_display_name, number_text);
            record = FAR_AT(record, 0);
            if (record != 0)
                record = find_record_by_key_8(record, 0x1c);
        }

        if ((record = find_record_by_key_8(FAR_AT(item, 0x14), 0x8d)) != 0) {
            number_text = format_corpse_name(item, record);
            strcat(item_display_name, space_text);
            strcat(item_display_name, number_text);
        } else {
            /* base name from the variant descriptor: class table entry
               (11 bytes a kind) -> descriptor (33 bytes a variant) */
            kind_entry = item_class_groups[BYTE_AT(item, 0x13)] +
                    (unsigned)BYTE_AT(item, 0x12) * 11U;
            descriptor = FAR_AT(kind_entry, 5) +
                         (unsigned)BYTE_AT(item, 0x0f) * 33U;
            strcat(item_display_name, space_text);
            strcat(item_display_name, FAR_AT(descriptor, 0));
        }
        if (plural)
            strcat(item_display_name, plural_text);

        /* flag 0x200: sum the power effects (kind 0x9b) into one bonus */
        if ((WORD_AT(item, 0x10) & 0x200) != 0) {
            total = 0;
            record = find_record_by_key_8(FAR_AT(item, 0x14), 0x9b);
            while (record != 0) {
                total += WORD_AT(record, 0x12);
                record = find_record_by_key_8(FAR_AT(record, 0), 0x9b);
            }
            if (total >= 0)
                strcat(item_display_name, positive_text);
            else
                strcat(item_display_name, space_text);
            number_text = itoa(total, number, 10);
            strcat(item_display_name, number_text);
        }

        /* flag 0x100: sum the to-hit (tag 0x408) and damage (tag 0x409)
           bonuses separately */
        if ((WORD_AT(item, 0x10) & 0x100) != 0) {
            total = 0;
            record = find_record_by_key_14(FAR_AT(item, 0x14), 0x408);
            while (record != 0) {
                total += WORD_AT(record, 0x12);
                record = find_record_by_key_14(FAR_AT(record, 0), 0x408);
            }
            if (total >= 0)
                strcat(item_display_name, positive_text);
            else
                strcat(item_display_name, space_text);
            number_text = itoa(total, number, 10);
            strcat(item_display_name, number_text);

            total = 0;
            record = find_record_by_key_14(FAR_AT(item, 0x14), 0x409);
            while (record != 0) {
                total += WORD_AT(record, 0x12);
                record = find_record_by_key_14(FAR_AT(record, 0), 0x409);
            }
            if (total >= 0)
                strcat(item_display_name, positive_text);
            else
                strcat(item_display_name, space_text);
            number_text = itoa(total, number, 10);
            strcat(item_display_name, number_text);
        }

        /* "of X, Y" suffixes from kind-0x2d effects; the first one also
           prints the item's level as " L%d" */
        record = find_record_by_key_8(FAR_AT(item, 0x14), 0x2d);
        total = 1;
        while (record != 0) {
            if (total) {
                strcat(item_display_name, of_text);
                total = 0;
                if (record != 0) {
                    strcat(item_display_name, level_text);
                    value = WORD_AT(item, 8);
                    sprintf(number, decimal_format, value);
                    strcat(item_display_name, number);
                }
            } else {
                strcat(item_display_name, comma_text);
            }
            strcat(item_display_name,
                   FAR_AT(item_definitions +
                              (unsigned)WORD_AT(record, 0x0e) * 33U,
                          5));
            record = FAR_AT(record, 0);
            if (record != 0)
                record = find_record_by_key_8(record, 0x2d);
        }

        /* charges (kind 12) print as " (N)" */
        if ((record = find_record_by_key_8(FAR_AT(item, 0x14), 12)) != 0) {
            strcat(item_display_name, open_text);
            number_text = itoa(WORD_AT(record, 0x12), number, 10);
            strcat(item_display_name, number_text);
            strcat(item_display_name, close_text);
        }
    } else {
        kind_entry = item_class_groups[BYTE_AT(item, 0x13)] +
                (unsigned)BYTE_AT(item, 0x12) * 11U;
        descriptor = FAR_AT(kind_entry, 5) +
                     (unsigned)BYTE_AT(item, 0x0f) * 33U;
        number_text = FAR_AT(descriptor, 0);
        strcat(item_display_name, space_text);
        strcat(item_display_name, number_text);
        if (plural)
            strcat(item_display_name, plural_text);
    }

    if ((WORD_AT(item, 0x10) & 4) != 0)
        strcat(item_display_name, unpaid_text);

    if ((BYTE_AT(hero, 0x2d) & 0x10) != 0 ||
        find_record_by_key_8(FAR_AT(hero, 8), 0x89) != 0)
        randomize_text(item_display_name);

return_name:
    return item_display_name;
}


#undef item_definitions
#undef acting_creature
#undef hero
