/* First-letter lookup in the name-template table recovered from MAJIK.EXE. */

extern char far * far command_text[];
extern unsigned char far nd005;
/* Fifty-two far pointers at nd005+0xDF2 (catalog 7 NAME_TEMPLATES). */
#define command_text ((char far * far *)(&nd005 + 3570))

/* Return the index of the first of the fifty-two template strings whose
   first character matches; falls off the table (52) with no match. */
int find_name_template_by_letter(char command)
{
    char text[4];
    register int index;

    for (index = 0; index < 52; ++index) {
        strcpy(text, command_text[index]);
        if (command == text[0])
            break;
    }
    return index;
}

#undef command_text
