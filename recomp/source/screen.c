#include "gstate.h"
/* Screen/table initialization routines recovered from MAJIK.EXE. */

#ifndef QMAJIK_SCREEN_COMMON
#define QMAJIK_SCREEN_COMMON

extern int strcpy(char far *destination, char far *source);

/* One 64-byte menu slot of the caption block: the entry text and the
   record it stands for (cleared as a long). */
struct screen_entry {
    char text[60];
    long record;
};

#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == 1
#ifdef QMAJIK_NATIVE_DATA_MENU
#define screen_entries \
    (*(struct screen_entry near (*)[64])((unsigned char near *)&nd005 + 178))
#define screen_table_state (*(int near *)((unsigned char near *)&nd005 + 3778))
#define screen_entry_count (*(int near *)((unsigned char near *)&nd005 + 3780))
#define message_13d9 ((char near *)&nd005 + 5081)
#else
struct screen_entry screen_entries[64];
int screen_table_state;
int screen_entry_count;
char message_13d9[] = "";
#endif

/* Empty the menu-slot table: blank each filled entry's text, drop its
   record, and reset both counters (the next-label counter at nd005+3778
   and the filled-slot count at +3780). */
int clear_screen_entries(void)
{
    register int index;

    for (index = 0; index < screen_entry_count; ++index) {
        screen_entries[index].record = 0L;
        strcpy(screen_entries[index].text, message_13d9);
    }
    screen_table_state = 0;
    screen_entry_count = 0;
    return 0;
}

#ifdef QMAJIK_NATIVE_DATA_MENU
#undef message_13d9
#undef screen_entry_count
#undef screen_table_state
#undef screen_entries
#endif
#endif

extern void setgraphmode(int page);
extern void draw_layered_viewport_border(void);
extern void putimage(int x, int y, void far *image, int operation);

#if !defined(QMAJIK_PART) || QMAJIK_PART == 2
extern unsigned char display_mode;
#define display_mode_value (*(int far *)&display_mode)
/* Pixel steps of one square, from the display block (0x5_22cb/0x5_22e3). */
#define cell_width (*(int far *)(&display_mode + 26U))
#define cell_height (*(int far *)(&display_mode + 50U))
/* The wipe image at DGROUP+0x110 (0x4_0680) that blanks one square. */
#define screen_image \
    (*(void far * near *)(QMAJIK_GAME_DATA_BASE + 272U))

/* Blank the screen rows a menu page will use: video class 2 resets the
   mode and redraws the border; otherwise the wipe image blanks each of
   the 24 cells across every requested row. */
int clear_screen_rows(int rows)
{
    register int row;
    register int column;

    if (display_mode_value == 2) {
        setgraphmode(4);
        draw_layered_viewport_border();
    } else {
        for (row = 1; row < rows + 1; ++row)
            for (column = 0; column < 24; ++column)
                putimage((column + 1) * cell_width,
                                  cell_height * row, screen_image, 0);
    }
    return 0;
}

#undef screen_image
#undef cell_height
#undef cell_width
#undef display_mode_value
#endif

extern void process_stage_one(void far *context);
extern void process_stage_two(void far *context);
extern void process_stage_three(void far *context);
extern void process_stage_four(void far *context);
extern void process_stage_five(void far *context);

#if !defined(QMAJIK_PART) || QMAJIK_PART == 3
/* Run the five per-draw stages in order over one context. */
int process_all_stages(void far *context)
{
    process_stage_one(context);
    process_stage_two(context);
    process_stage_three(context);
    process_stage_four(context);
    process_stage_five(context);
    return 0;
}
#endif
