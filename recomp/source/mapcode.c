#include "gstate.h"
/* Random map-code selection recovered from MAJIK.EXE. */

extern int random_below(int upper);
extern unsigned char nd003a;
#define map_code_byte (*(unsigned char far *)(&nd003a + 16600U))
#define map_code_word (*(int far *)(QMAJIK_GAME_DATA_BASE + 10U))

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
