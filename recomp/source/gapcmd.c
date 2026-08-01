/* Unnamed command-character lookup recovered from MAJIK.EXE. */

extern char far * far command_text[];
extern int far copy_text(char far *destination, char far *source);

int find_unnamed_command(char command)
{
    char text[4];
    register int index;

    for (index = 0; index < 52; ++index) {
        copy_text(text, command_text[index]);
        if (command == text[0])
            break;
    }
    return index;
}
