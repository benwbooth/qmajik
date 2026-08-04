/* Unnamed continue-prompt key wait recovered from MAJIK.EXE. */

#include <stdio.h>

extern unsigned char display_mode;
#define unnamed_text_color \
    (*(int far *)((unsigned char far *)&display_mode + 44U))

#ifdef QMAJIK_NATIVE_DATA_C041
#define unnamed_continue_prompt ((char near *)QMAJIK_ND000_ADDRESS(457))
#else
#define unnamed_continue_prompt " - strike <RETURN> to continue - "
#endif

int wait_for_unnamed_continue(void)
{
    char key;

    fflush(stdin);
    moveto(1, 1);
    draw_game_text(unnamed_text_color, unnamed_continue_prompt);
    key = getc(stdin);
    fflush(stdin);
    key = (char)key;
    return 0;
}
