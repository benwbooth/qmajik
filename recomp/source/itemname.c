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

extern char far *find_primary_record(char far *record, int kind);
extern char far *find_secondary_record(char far *record, int kind);
extern int random_one_to(int limit);
extern char far *build_embedded_item_name(char far *item, char far *record);
extern void scramble_display_name(char far *text);

extern char far *current_actor;
extern char far *view_actor;

char item_display_name[1];
char far *item_override_names_a[1];
char far *item_override_names_b[1];
char far *item_class_groups[1];
extern char far item_definitions[];

char burning_text[] = "";
char space_text[] = "";
char bunch_text[] = "";
char group_text[] = "";
char pile_text[] = "";
char broken_text[] = "";
char silver_text[] = "";
char iron_text[] = "";
char wooden_text[] = "";
char tin_text[] = "";
char steel_text[] = "";
char positive_text[] = "";
char level_text[] = "";
char comma_text[] = "";
char open_text[] = "";
char close_text[] = "";
char plural_text[] = "";
char unpaid_text[] = "";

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

    if ((record = find_primary_record(FAR_AT(item, 0x14), 0x8012)) != 0)
        strcat(item_display_name, burning_text);

    if ((record = find_primary_record(FAR_AT(item, 0x14), 0x95)) != 0) {
        strcat(item_display_name, space_text);
        strcat(item_display_name,
               item_override_names_a[WORD_AT(record, 0x12)]);
        goto return_name;
    }

    record = find_primary_record(FAR_AT(item, 0x14), 10);
    if (record != 0 && WORD_AT(record, 0x12) != 1) {
        if (random_one_to(60) < 21)
            strcat(item_display_name, bunch_text);
        else if (random_one_to(60) < 21)
            strcat(item_display_name, group_text);
        else
            strcat(item_display_name, pile_text);
        number_text = itoa(WORD_AT(record, 0x12), number, 10);
        strcat(item_display_name, number_text);
        total = strlen(item_display_name);
        plural = 1;
    }

    if ((record = find_primary_record(FAR_AT(item, 0x14), 0x94)) != 0) {
        number_text = item_override_names_b[WORD_AT(record, 0x12)];
        strcat(item_display_name, number_text);
        goto return_name;
    }

    if ((record = find_primary_record(FAR_AT(item, 0x14), 0x8e)) != 0)
        strcat(item_display_name, broken_text);

    if ((record = find_primary_record(FAR_AT(item, 0x14), 4)) != 0) {
        switch (WORD_AT(record, 0x12)) {
        case 0x36: strcat(item_display_name, silver_text); break;
        case 0x2e: strcat(item_display_name, iron_text); break;
        case 0x24: strcat(item_display_name, wooden_text); break;
        case 0: strcat(item_display_name, tin_text); break;
        case 2: strcat(item_display_name, steel_text); break;
        }
    }

    if ((record = find_primary_record(FAR_AT(current_actor, 8), 0xa8)) != 0 &&
        WORD_AT(record, 0x12) >= WORD_AT(item, 8))
        WORD_AT(item, 0x10) |= 2;
    if ((int)BYTE_AT(view_actor, 0x28) - 7 > WORD_AT(item, 8))
        WORD_AT(item, 0x10) |= 2;

    if ((WORD_AT(item, 0x10) & 2) != 0 &&
        (WORD_AT(item, 0x10) & 8) != 0) {
        record = find_primary_record(FAR_AT(item, 0x14), 0x1c);
        while (record != 0) {
            number_text = FAR_AT(item_definitions +
                                     (unsigned)WORD_AT(record, 0x0e) * 33U,
                                 5);
            strcat(item_display_name, number_text);
            record = FAR_AT(record, 0);
            if (record != 0)
                record = find_primary_record(record, 0x1c);
        }

        if ((record = find_primary_record(FAR_AT(item, 0x14), 0x8d)) != 0) {
            number_text = build_embedded_item_name(item, record);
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
            record = find_primary_record(FAR_AT(item, 0x14), 0x9b);
            while (record != 0) {
                total += WORD_AT(record, 0x12);
                record = find_primary_record(FAR_AT(record, 0), 0x9b);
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
            record = find_secondary_record(FAR_AT(item, 0x14), 0x408);
            while (record != 0) {
                total += WORD_AT(record, 0x12);
                record = find_secondary_record(FAR_AT(record, 0), 0x408);
            }
            if (total >= 0)
                strcat(item_display_name, positive_text);
            else
                strcat(item_display_name, space_text);
            number_text = itoa(total, number, 10);
            strcat(item_display_name, number_text);

            total = 0;
            record = find_secondary_record(FAR_AT(item, 0x14), 0x409);
            while (record != 0) {
                total += WORD_AT(record, 0x12);
                record = find_secondary_record(FAR_AT(record, 0), 0x409);
            }
            if (total >= 0)
                strcat(item_display_name, positive_text);
            else
                strcat(item_display_name, space_text);
            number_text = itoa(total, number, 10);
            strcat(item_display_name, number_text);
        }

        record = find_primary_record(FAR_AT(item, 0x14), 0x2d);
        total = 1;
        while (record != 0) {
            if (total) {
                strcat(item_display_name, of_text);
                total = 0;
                if (record != 0) {
                    strcat(item_display_name, level_text);
                    value = WORD_AT(item, 8);
                    sprintf(number, "%d", value);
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
                record = find_primary_record(record, 0x2d);
        }

        if ((record = find_primary_record(FAR_AT(item, 0x14), 12)) != 0) {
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
        find_primary_record(FAR_AT(current_actor, 8), 0x89) != 0)
        scramble_display_name(item_display_name);

return_name:
    return item_display_name;
}
