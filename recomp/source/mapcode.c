/* Random map-code selection recovered from MAJIK.EXE. */

extern int random_below(int upper);
extern unsigned char far map_code_byte;
extern int far map_code_word;

int select_random_map_code(void)
{
    register int choice;

    choice = random_below(5);
    switch (choice) {
    case 1:
        map_code_word = map_code_byte = 0xfa;
        break;
    case 2:
        map_code_word = map_code_byte = 0xf2;
        break;
    case 3:
        map_code_word = map_code_byte = 0xf3;
        break;
    case 4:
        map_code_word = map_code_byte = 0xf4;
        break;
    case 5:
        map_code_word = map_code_byte = 0xf5;
        break;
    }
    return 0;
}
