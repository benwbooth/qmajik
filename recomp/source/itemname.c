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

#define current_actor \
    (*(char far * far *)(QMAJIK_GAME_DATA_BASE + 323U))
#define view_actor (*(char far * far *)(QMAJIK_GAME_DATA_BASE + 309U))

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

char far *format_item_display_name(char far *item)
{
    char far *number_text;
    char number[10];
    char far *definition;
    char far *group;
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

    if ((record = find_record_by_key_8(FAR_AT(current_actor, 8), 0xa8)) != 0 &&
        WORD_AT(record, 0x12) >= WORD_AT(item, 8))
        WORD_AT(item, 0x10) |= 2;
    if ((int)BYTE_AT(view_actor, 0x28) - 7 > WORD_AT(item, 8))
        WORD_AT(item, 0x10) |= 2;

    if ((WORD_AT(item, 0x10) & 2) != 0 &&
        (WORD_AT(item, 0x10) & 8) != 0) {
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
            group = item_class_groups[BYTE_AT(item, 0x13)] +
                    (unsigned)BYTE_AT(item, 0x12) * 11U;
            definition = FAR_AT(group, 5) +
                         (unsigned)BYTE_AT(item, 0x0f) * 33U;
            strcat(item_display_name, space_text);
            strcat(item_display_name, FAR_AT(definition, 0));
        }
        if (plural)
            strcat(item_display_name, plural_text);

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

        if ((record = find_record_by_key_8(FAR_AT(item, 0x14), 12)) != 0) {
            strcat(item_display_name, open_text);
            number_text = itoa(WORD_AT(record, 0x12), number, 10);
            strcat(item_display_name, number_text);
            strcat(item_display_name, close_text);
        }
    } else {
        group = item_class_groups[BYTE_AT(item, 0x13)] +
                (unsigned)BYTE_AT(item, 0x12) * 11U;
        definition = FAR_AT(group, 5) +
                     (unsigned)BYTE_AT(item, 0x0f) * 33U;
        number_text = FAR_AT(definition, 0);
        strcat(item_display_name, space_text);
        strcat(item_display_name, number_text);
        if (plural)
            strcat(item_display_name, plural_text);
    }

    if ((WORD_AT(item, 0x10) & 4) != 0)
        strcat(item_display_name, unpaid_text);

    if ((BYTE_AT(current_actor, 0x2d) & 0x10) != 0 ||
        find_record_by_key_8(FAR_AT(current_actor, 8), 0x89) != 0)
        randomize_text(item_display_name);

return_name:
    return item_display_name;
}


#undef item_definitions
#undef view_actor
#undef current_actor
