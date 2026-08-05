#include "qapi.h"
#include "qconst.h"
/* First-letter lookup in the name-template table. */

extern char far * far command_text[];
extern unsigned char far menu_display_data;
/* Fifty-two far pointers at menu_display_data+0xDF2 (catalog 7 NAME_TEMPLATES). */
#define command_text \
    ((char far * far *)(&menu_display_data + \
        QMAJIK_NAME_TEMPLATE_TABLE_OFFSET))

/* Return the index of the first of the fifty-two template strings whose
   first character matches; falls off the table (52) with no match. */
int find_name_template_by_letter(char command)
{
    char text[QMAJIK_ITEM_KIND_NAME_BYTES];
    register int index;

    for (index = 0; index < QMAJIK_NAME_TEMPLATE_COUNT; ++index) {
        strcpy(text, command_text[index]);
        if (command == text[0])
            break;
    }
    return index;
}

#undef command_text
