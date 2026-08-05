#include "qapi.h"
#include "gstate.h"
#include "menus.h"
/* Screen/table initialization routines recovered from MAJIK.EXE. */

#ifndef QMAJIK_SCREEN_COMMON
#define QMAJIK_SCREEN_COMMON

#ifndef __clang__
extern int strcpy(char far *destination, char far *source);
#endif

#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_PRIMARY
#ifdef QMAJIK_NATIVE_DATA_MENU
#define screen_entries \
    (*(qmajik_menu_entry near (*)[QMAJIK_MENU_SCREEN_CAPACITY]) \
         ((unsigned char near *)&menu_display_data + \
          QMAJIK_MENU_ENTRY_DATA_OFFSET))
#define screen_table_state \
    (*(int near *)((unsigned char near *)&menu_display_data + \
                   QMAJIK_MENU_LABEL_COUNTER_OFFSET))
#define screen_entry_count \
    QMAJIK_MENU_LIST_COUNT_NEAR(menu_display_data)
#define empty_text ((char near *)&menu_display_data + 5081)
#else
qmajik_menu_entry screen_entries[QMAJIK_MENU_SCREEN_CAPACITY];
int screen_table_state;
int screen_entry_count;
char empty_text[] = "";
#endif

/* Empty the menu-slot table: blank each filled entry's text, drop its
   record, and reset both counters (the next-label counter at menu_display_data+3778
   and the filled-slot count at +3780). */
int clear_screen_entries(void)
{
    register int index;

    for (index = 0; index < screen_entry_count; ++index) {
        screen_entries[index].target.storage = 0L;
        strcpy(screen_entries[index].text, empty_text);
    }
    screen_table_state = 0;
    screen_entry_count = 0;
    return 0;
}

#ifdef QMAJIK_NATIVE_DATA_MENU
#undef empty_text
#undef screen_entry_count
#undef screen_table_state
#undef screen_entries
#endif
#endif

#ifndef __clang__
extern void setgraphmode(int page);
#endif
#ifndef __clang__
extern void draw_layered_viewport_border(void);
#endif
#ifndef __clang__
extern void putimage(int x, int y, void far *image, int operation);
#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_SECONDARY
enum screen_clear_rule {
    SCREEN_CLEAR_CGA_COLOUR_CLASS = 2,
    SCREEN_CLEAR_CGA_GRAPHICS_MODE = 4,
    SCREEN_CLEAR_FIRST_ROW = 1,
    SCREEN_CLEAR_COLUMNS = 24,
    SCREEN_CLEAR_COPY_OPERATION = 0
};

extern unsigned char video_class;
#define screen_display \
    (*(qmajik_display_runtime far *) \
         ((unsigned char far *)&video_class - \
          QMAJIK_DISPLAY_SETUP_PREFIX_BYTES))

/* Blank the screen rows a menu page will use: video class 2 resets the
   mode and redraws the border; otherwise the wipe image blanks each of
   the 24 cells across every requested row. */
int clear_screen_rows(int rows)
{
    register int row;
    register int column;

    if (screen_display.video_class == SCREEN_CLEAR_CGA_COLOUR_CLASS) {
        setgraphmode(SCREEN_CLEAR_CGA_GRAPHICS_MODE);
        draw_layered_viewport_border();
    } else {
        for (row = SCREEN_CLEAR_FIRST_ROW;
             row < rows + SCREEN_CLEAR_FIRST_ROW; ++row)
            for (column = 0; column < SCREEN_CLEAR_COLUMNS; ++column)
                putimage((column + 1) * screen_display.cell_width,
                         screen_display.cell_height * row,
                         shared_game_state.view_wipe_image,
                         SCREEN_CLEAR_COPY_OPERATION);
    }
    return 0;
}

#undef screen_display
#endif

#ifndef __clang__
extern void process_stage_one(void far *context);
#endif
#ifndef __clang__
extern void process_stage_two(void far *context);
#endif
#ifndef __clang__
extern void process_stage_three(void far *context);
#endif
#ifndef __clang__
extern void process_stage_four(void far *context);
#endif
#ifndef __clang__
extern void process_stage_five(void far *context);
#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_TERTIARY
/* Run the five per-draw stages in order over one context. */
int refresh_creature_panel(void far *context)
{
    process_stage_one(context);
    process_stage_two(context);
    process_stage_three(context);
    process_stage_four(context);
    process_stage_five(context);
    return 0;
}
#endif
