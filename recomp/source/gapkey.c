/* Unnamed continue-prompt key wait recovered from MAJIK.EXE. */

#include <graphics.h>
#include <stdio.h>

extern int far graphics_text_color;
extern int far draw_game_text(int color, char far *text);

int wait_for_unnamed_continue(void)
{
    char key;

    fflush(stdin);
    moveto(1, 1);
    draw_game_text(graphics_text_color,
                   " - strike <RETURN> to continue - ");
    key = getc(stdin);
    fflush(stdin);
    key = (char)key;
    return 0;
}
