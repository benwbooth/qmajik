#include "qapi.h"
/* Display the continue prompt and wait for a key (MAJIK+0x5959). */

#include <stdio.h>

extern unsigned char video_class;
/* The presentation context's text colour (image 0x522DD). */
#define continue_text_color \
    (*(int far *)((unsigned char far *)&video_class + 44U))

#ifdef QMAJIK_GAME_INITIALIZATION_DATA_LAYOUT
#define continue_prompt ((char near *)QMAJIK_GAME_DATA_ADDRESS(457))
#else
#define continue_prompt " - strike <RETURN> to continue - "
#endif

/* Flushes stdin, prints the continue prompt at the top corner, and
   blocks on getc for the RETURN; the key itself is discarded. */
int wait_for_continue_key(void)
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
