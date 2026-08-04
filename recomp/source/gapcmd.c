/* Unnamed command-character lookup recovered from MAJIK.EXE. */

extern char far * far command_text[];
extern unsigned char far nd005;
#define command_text ((char far * far *)(&nd005 + 3570))

int find_unnamed_command(char command)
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
