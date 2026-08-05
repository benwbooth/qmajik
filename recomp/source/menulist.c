#include "qapi.h"
#include "gstate.h"
#include "menus.h"
/* Paged record-selection list recovered from MAJIK.EXE. */

enum menu_list_layout {
    MENU_LIST_LAST_KEY_STATE_OFFSET = 96
};

enum menu_list_text_offset {
    MENU_LIST_OPEN_TEXT_OFFSET = 5085,
    MENU_LIST_PROMPT_TEXT_OFFSET = 5086,
    MENU_LIST_SEPARATOR_TEXT_OFFSET = 5088,
    MENU_LIST_CLOSE_TEXT_OFFSET = 5092,
    MENU_LIST_ENTRY_FORMAT_OFFSET = 5101,
    MENU_LIST_MORE_TEXT_OFFSET = 5104,
    MENU_LIST_PAGE_CLOSE_TEXT_OFFSET = 5134
};

enum menu_list_rule {
    MENU_LIST_PAGE_ENTRIES = 14,
    MENU_LIST_PAGING_THRESHOLD = 15,
    MENU_LIST_PAGED_LAYOUT_LIMIT = 16,
    MENU_LIST_SINGLE_PAGE_EXTRA_LINE = 1,
    MENU_LIST_FIRST_DISPLAY_LINE = 1,
    MENU_LIST_CHARACTER_HEIGHT_DIVISOR = 2,
    MENU_LIST_LINE_TOP_PADDING = 5,
    MENU_LIST_MAXIMUM_TEXT_WIDTH = 56,
    MENU_LIST_ESCAPE_KEY = 27,
    MENU_LIST_FULL_PAGE_KEY = '?',
    MENU_LIST_NEXT_PAGE_KEY = ' ',
    MENU_LIST_PREVIOUS_PAGE_KEY = '-'
};

typedef unsigned char menu_selection_key;

#ifndef QMAJIK_NATIVE_DATA_MENU
extern unsigned char menu_display_data;
#endif

#define menu_list_count \
    QMAJIK_MENU_LIST_COUNT_NEAR(menu_display_data)
#define menu_list_names \
    (*(char far * near (*)[QMAJIK_MENU_ENTRY_CAPACITY]) \
         ((unsigned char near *)&menu_display_data + \
          QMAJIK_MENU_LABEL_DATA_OFFSET))
#define menu_list_entries \
    (*(qmajik_menu_entry near (*)[QMAJIK_MENU_ENTRY_CAPACITY]) \
         ((unsigned char near *)&menu_display_data + \
          QMAJIK_MENU_ENTRY_DATA_OFFSET))

extern unsigned char video_class;
extern char far shared_message_buffer[];
#define menu_list_screen                                             \
    (*(qmajik_display_runtime far *)                                 \
         ((unsigned char far *)&video_class - QMAJIK_DISPLAY_SETUP_PREFIX_BYTES))
#define menu_list_buffer shared_message_buffer
/* DGROUP+0x60: the one-character string the key echo draws through. */
#define menu_list_last_key \
    (*(unsigned char far *)(QMAJIK_GAME_DATA_BASE + \
                            MENU_LIST_LAST_KEY_STATE_OFFSET))

#ifndef __clang__
extern int strcpy(char far *destination, char far *source);
#endif
#ifndef __clang__
extern int strcat(char far *destination, char far *source);
#endif
#ifndef __clang__
extern int write_message_line(char far *message);
#endif
#ifndef __clang__
extern int read_key_code(void);
#endif
#ifndef __clang__
extern int read_and_echo_key(void);
#endif
#ifndef __clang__
extern int moveto(int x, int y);
#endif
#ifndef __clang__
extern int sprintf(char far *destination,
                            char far *format, ...);
#endif
#ifndef __clang__
extern int strlen(char far *text);
#endif
#ifndef __clang__
extern int draw_game_text();
#endif
#ifndef __clang__
extern char far *format_item_display_name();
#endif
#ifndef QMAJIK_MENU_TRANSLATION_UNIT
#ifndef __clang__
extern void prepare_menu_list(int limit);
#endif
#ifndef __clang__
extern void begin_menu_page(int limit);
#endif
#ifndef __clang__
extern void finish_menu_list(int limit);
#endif
#endif

#ifdef QMAJIK_NATIVE_DATA_MENU
#define menu_list_open \
    ((char near *)&menu_display_data + MENU_LIST_OPEN_TEXT_OFFSET)
#define menu_list_separator \
    ((char near *)&menu_display_data + MENU_LIST_SEPARATOR_TEXT_OFFSET)
#define menu_list_close \
    ((char near *)&menu_display_data + MENU_LIST_CLOSE_TEXT_OFFSET)
#define menu_list_page_close \
    ((char near *)&menu_display_data + MENU_LIST_PAGE_CLOSE_TEXT_OFFSET)
#define menu_list_more \
    ((char near *)&menu_display_data + MENU_LIST_MORE_TEXT_OFFSET)
#define menu_list_prompt \
    ((char near *)&menu_display_data + MENU_LIST_PROMPT_TEXT_OFFSET)
#define menu_list_entry_format \
    ((char near *)&menu_display_data + MENU_LIST_ENTRY_FORMAT_OFFSET)
#else
char menu_list_open[] = " [";
char menu_list_separator[] = " - ";
char menu_list_close[1] = {0};
#define menu_list_page_close menu_list_close
char menu_list_more[] = ", <SPACE> next pg, - prev pg,";
char menu_list_prompt[] = "[";
char menu_list_entry_format[] = "%s";
#endif

/* Show the "[a - x]" prompt for the current menu list and read the pick.
   '?' opens the full page view (fourteen entries a page, SPACE and '-'
   turn pages, entries clipped to fifty-six characters); the key echoes
   through the one-character buffer at DGROUP+0x60. Answers the record
   whose entry key matches, or null. */
void far *select_menu_list_record(char far *prompt,
                                  int open_full_page_immediately)
{
    int line;
    int last_index;
    int text_width;
    int page_layout_limit;
    int full_page_opened;
    void far *selected_record;
    menu_selection_key key;
    register int index;
    register int first_index;

    if (menu_list_count == 0)
        return 0;

    key = 0;
    full_page_opened = 0;
    if (open_full_page_immediately == 0) {
        strcpy(menu_list_buffer, prompt);
        strcat(menu_list_buffer, menu_list_open);
        strcat(menu_list_buffer, menu_list_names[0]);
        strcat(menu_list_buffer, menu_list_separator);
        strcat(menu_list_buffer,
                    menu_list_names[menu_list_count - 1]);
        strcat(menu_list_buffer, menu_list_close);
        write_message_line(menu_list_buffer);
        key = (unsigned char)read_key_code();
        menu_list_last_key = key;
        draw_game_text(menu_list_screen.text_colour,
                       &menu_list_last_key);
    } else {
        key = MENU_LIST_FULL_PAGE_KEY;
    }

    first_index = 0;
    last_index = menu_list_count > MENU_LIST_PAGE_ENTRIES
                     ? MENU_LIST_PAGE_ENTRIES
                     : menu_list_count - 1;
    page_layout_limit = menu_list_count > MENU_LIST_PAGING_THRESHOLD
                            ? MENU_LIST_PAGED_LAYOUT_LIMIT
                            : menu_list_count +
                                  MENU_LIST_SINGLE_PAGE_EXTRA_LINE;
    prepare_menu_list(page_layout_limit);

    while (key == MENU_LIST_FULL_PAGE_KEY) {
        begin_menu_page(page_layout_limit);
        line = MENU_LIST_FIRST_DISPLAY_LINE;
        full_page_opened = 1;
        index = first_index;
        while (index < last_index + 1) {
            text_width = 0;
            moveto(
                menu_list_screen.cell_width,
                (menu_list_screen.character_height /
                     MENU_LIST_CHARACTER_HEIGHT_DIVISOR +
                 MENU_LIST_LINE_TOP_PADDING) * line++ +
                    menu_list_screen.cell_height);
            sprintf(menu_list_buffer,
                             menu_list_entry_format,
                             &menu_list_entries[index].text[0]);
            text_width = strlen(menu_list_buffer);
            draw_game_text(menu_list_screen.text_colour,
                           menu_list_buffer);
            if (menu_list_entries[index].target.record == 0)
                break;
            sprintf(
                menu_list_buffer, menu_list_entry_format,
                format_item_display_name(
                    menu_list_entries[index].target.record));
            text_width += strlen(menu_list_buffer);
            if (text_width > MENU_LIST_MAXIMUM_TEXT_WIDTH)
                menu_list_buffer[
                    strlen(menu_list_buffer) -
                    (text_width - MENU_LIST_MAXIMUM_TEXT_WIDTH)] = 0;
            draw_game_text(menu_list_screen.text_colour,
                           menu_list_buffer);
            ++index;
        }

        strcpy(menu_list_buffer, prompt);
        strcat(menu_list_buffer, menu_list_prompt);
        strcat(menu_list_buffer, menu_list_names[first_index]);
        strcat(menu_list_buffer, menu_list_separator);
        strcat(menu_list_buffer, menu_list_names[last_index]);
        if (menu_list_count > MENU_LIST_PAGING_THRESHOLD)
            strcat(menu_list_buffer, menu_list_more);
        strcat(menu_list_buffer, menu_list_page_close);
        write_message_line(menu_list_buffer);
        key = (unsigned char)read_and_echo_key();
        menu_list_last_key = key;
        draw_game_text(menu_list_screen.text_colour,
                       &menu_list_last_key);

        if (key == MENU_LIST_ESCAPE_KEY)
            break;
        if (key == MENU_LIST_NEXT_PAGE_KEY &&
            menu_list_count > MENU_LIST_PAGING_THRESHOLD) {
            {
                if (last_index + MENU_LIST_PAGE_ENTRIES <=
                    menu_list_count - 1) {
                    last_index += MENU_LIST_PAGE_ENTRIES;
                    first_index += MENU_LIST_PAGE_ENTRIES;
                } else {
                    last_index = menu_list_count - 1;
                    first_index = last_index - MENU_LIST_PAGE_ENTRIES;
                }
            }
        } else {
            if (key != MENU_LIST_PREVIOUS_PAGE_KEY ||
                menu_list_count <= MENU_LIST_PAGING_THRESHOLD)
                break;
            {
                if (first_index - MENU_LIST_PAGE_ENTRIES >= 0) {
                    first_index -= MENU_LIST_PAGE_ENTRIES;
                    last_index -= MENU_LIST_PAGE_ENTRIES;
                } else {
                    first_index = 0;
                    last_index = first_index + MENU_LIST_PAGE_ENTRIES;
                }
            }
        }
        key = MENU_LIST_FULL_PAGE_KEY;
    }

    selected_record = 0;
    index = 0;
    while (index < menu_list_count) {
        if (menu_list_entries[index].text[0] == key) {
            selected_record = menu_list_entries[index].target.record;
            break;
        }
        ++index;
    }
    if (full_page_opened == 1)
        finish_menu_list(page_layout_limit);
    return selected_record;
}

#ifdef QMAJIK_NATIVE_DATA_MENU
#undef menu_list_entry_format
#undef menu_list_prompt
#undef menu_list_more
#undef menu_list_page_close
#undef menu_list_close
#undef menu_list_separator
#undef menu_list_open
#undef menu_list_entries
#undef menu_list_names
#undef menu_list_count
#endif

#undef menu_list_last_key
#undef menu_list_buffer
#undef menu_list_screen
