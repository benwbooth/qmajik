/* Continue-prompt key wait recovered from MAJIK.EXE (MAJIK+0x5959). */

#include <stdio.h>

extern unsigned char display_mode;
/* The presentation context's text colour (image 0x522DD). */
#define continue_text_color \
    (*(int far *)((unsigned char far *)&display_mode + 44U))

#ifdef QMAJIK_NATIVE_DATA_C041
#define continue_prompt ((char near *)QMAJIK_ND000_ADDRESS(457))
#else
#define continue_prompt " - strike <RETURN> to continue - "
#endif

/* Flushes stdin, prints the continue prompt at the top corner, and
   blocks on getc for the RETURN; the key itself is discarded. */
int wait_for_unnamed_continue(void)
{
    char key;

    fflush(stdin);
    moveto(1, 1);
    draw_game_text(continue_text_color, continue_prompt);
    key = getc(stdin);
    fflush(stdin);
    key = (char)key;
    return 0;
}
