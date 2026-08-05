#include "qapi.h"
#include "gstate.h"
/* Rubble-glyph choice for the level, recovered from MAJIK.EXE. */

#ifndef __clang__
extern int random_below(int upper);
#endif
extern unsigned char item_definition_data;
/* The chosen glyph lands twice: as a byte inside the ground-glyph table
   region (0x44BB8, item_definition_data + 16600) and as the word at 0x4057A the
   drawing code reads. */
#define map_code_byte (*(unsigned char far *)(&item_definition_data + 16600U))
#define chosen_rubble_word (*(int far *)(QMAJIK_GAME_DATA_BASE + 10U))

/* Choose the level's rubble glyph (MAJIK+0x0AEA5; the shims'
   choose_rubble_glyph): a d5 picks one of the five recovered rubble glyphs
   and writes it to both homes. */
int choose_rubble_glyph(void)
{
    register int choice;

    choice = random_below(5);
    switch (choice) {
    case 1:
        chosen_rubble_word = map_code_byte = QMAJIK_RUBBLE_GLYPH;
        break;
    case 2:
        chosen_rubble_word = map_code_byte = QMAJIK_RUBBLE_GLYPH_ONE;
        break;
    case 3:
        chosen_rubble_word = map_code_byte = QMAJIK_RUBBLE_GLYPH_TWO;
        break;
    case 4:
        chosen_rubble_word = map_code_byte = QMAJIK_RUBBLE_GLYPH_THREE;
        break;
    case 5:
        chosen_rubble_word = map_code_byte = QMAJIK_RUBBLE_GLYPH_FOUR;
        break;
    }
    return 0;
}
