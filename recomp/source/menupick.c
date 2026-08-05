#include "qapi.h"
#include "menus.h"
/* Paginated keyed-object menu recovered from MAJIK.EXE. */

enum object_menu_rule {
    OBJECT_MENU_PAGE_ENTRIES = 14,
    OBJECT_MENU_FIRST_ROW = 1,
    OBJECT_MENU_CHARACTER_HEIGHT_DIVISOR = 2,
    OBJECT_MENU_ROW_PADDING = 5,
    OBJECT_MENU_ESCAPE_KEY = 27,
    OBJECT_MENU_NEXT_PAGE_KEY = ' ',
    OBJECT_MENU_PREVIOUS_PAGE_KEY = '-'
};

extern qmajik_menu_entry menu_entries[];
extern int menu_entry_count;
extern char far *menu_boundary_names[];
extern unsigned char video_class;
extern char far shared_message_buffer[];
#define menu_display                                          \
    (*(qmajik_display_runtime far *)                          \
          ((unsigned char far *)&video_class - QMAJIK_DISPLAY_SETUP_PREFIX_BYTES))
#define menu_text_buffer shared_message_buffer
extern unsigned char far menu_display_data;
#define menu_entries \
    ((qmajik_menu_entry far *) \
         (&menu_display_data + QMAJIK_MENU_ENTRY_DATA_OFFSET))
#define menu_entry_count \
    QMAJIK_MENU_LIST_COUNT_FAR(menu_display_data)
#define menu_boundary_names \
    ((char far * far *) \
         (&menu_display_data + QMAJIK_MENU_LABEL_DATA_OFFSET))

#ifndef __clang__
extern void cleardevice(void);
#endif
#ifndef __clang__
extern void draw_layered_viewport_border(void);
#endif
#ifndef __clang__
extern char far *format_item_display_name();
#endif
#ifndef __clang__
extern int sprintf(char far *destination, char far *format, ...);
#endif
#ifndef __clang__
extern void draw_game_text_at(int colour, int across, int down, char far *text);
#endif
#ifndef __clang__
extern int strcpy(char far *destination, char far *source);
#endif
#ifndef __clang__
extern int strcat(char far *destination, char far *source);
#endif
#ifndef __clang__
extern int write_message_line(char far *text);
#endif
#ifndef __clang__
extern int read_and_echo_key(void);
#endif

/* The linked prompt pieces read, in the original data: "%s%s", " [",
   " - ", ", <SPACE> next page, - previous page,", and " <ESC> ] ". */
#ifdef QMAJIK_ITEM_COMMAND_DATA_OWNER
#define menu_line_format ((char near *)&item_command_data + 76)
#define menu_prompt_separator ((char near *)&item_command_data + 81)
#define menu_range_separator ((char near *)&item_command_data + 84)
#define menu_more_marker ((char near *)&item_command_data + 88)
#define menu_prompt_suffix ((char near *)&item_command_data + 126)
#else
static char menu_line_format[] = "menu line";
static char menu_prompt_separator[] = "separator";
static char menu_range_separator[] = "range";
static char menu_more_marker[] = "more";
static char menu_prompt_suffix[] = "suffix";
#endif

/* Draw the collected menu entries a page at a time (entries first
   through last, paged by fourteen with SPACE and '-'), prompt with the
   page's first and last selection letters, and return the record whose
   letter was pressed -- null when none matches or ESC backed out. */
void far *pick_menu_object(char far *prompt)
{
    int search_index;
    int entry_index;
    int row_number;
    void far *selection;
    unsigned char key;
    register int first_entry;
    register int last_entry;

    if (menu_entry_count == 0)
        return 0;

    key = 0;
    first_entry = 0;
    last_entry = menu_entry_count > OBJECT_MENU_PAGE_ENTRIES
        ? OBJECT_MENU_PAGE_ENTRIES : menu_entry_count - 1;

    while (key != OBJECT_MENU_ESCAPE_KEY) {
        cleardevice();
        draw_layered_viewport_border();
        row_number = OBJECT_MENU_FIRST_ROW;
        entry_index = first_entry;
        while (entry_index < last_entry + 1) {
            if (menu_entries[entry_index].target.record != 0) {
                /* The label (starting at its selection letter), then
                   the record's display name. */
                sprintf(menu_text_buffer, menu_line_format,
                        (char far *)&menu_entries[entry_index],
                        format_item_display_name(
                            menu_entries[entry_index].target.record));
                /* Successive lines sit half a character height plus
                   five pixels apart, one square step down the page. */
                draw_game_text_at(menu_display.text_colour,
                                  menu_display.cell_width,
                                  (menu_display.character_height /
                                       OBJECT_MENU_CHARACTER_HEIGHT_DIVISOR +
                                   OBJECT_MENU_ROW_PADDING) *
                                      row_number++ + menu_display.cell_height,
                                  menu_text_buffer);
            }
            entry_index++;
        }

        strcpy(menu_text_buffer, prompt);
        strcat(menu_text_buffer, menu_prompt_separator);
        strcat(menu_text_buffer, menu_boundary_names[first_entry]);
        strcat(menu_text_buffer, menu_range_separator);
        strcat(menu_text_buffer, menu_boundary_names[last_entry]);
        if (menu_entry_count > OBJECT_MENU_PAGE_ENTRIES)
            strcat(menu_text_buffer, menu_more_marker);
        strcat(menu_text_buffer, menu_prompt_suffix);
        write_message_line(menu_text_buffer);
        key = read_and_echo_key();
        if (key == OBJECT_MENU_ESCAPE_KEY)
            break;
        if (key == OBJECT_MENU_NEXT_PAGE_KEY &&
            menu_entry_count > OBJECT_MENU_PAGE_ENTRIES) {
            if (last_entry + OBJECT_MENU_PAGE_ENTRIES <=
                menu_entry_count - 1) {
                last_entry += OBJECT_MENU_PAGE_ENTRIES;
                first_entry += OBJECT_MENU_PAGE_ENTRIES;
            }
            else {
                last_entry = menu_entry_count - 1;
                first_entry = last_entry - OBJECT_MENU_PAGE_ENTRIES;
            }
        }
        else if (key == OBJECT_MENU_PREVIOUS_PAGE_KEY &&
                 menu_entry_count > OBJECT_MENU_PAGE_ENTRIES) {
            if (first_entry - OBJECT_MENU_PAGE_ENTRIES >= 0) {
                first_entry -= OBJECT_MENU_PAGE_ENTRIES;
                last_entry -= OBJECT_MENU_PAGE_ENTRIES;
            }
            else {
                first_entry = 0;
                last_entry = first_entry + OBJECT_MENU_PAGE_ENTRIES;
            }
        }
        else
            break;
    }

    selection = 0;
    search_index = 0;
    while (search_index < menu_entry_count) {
        if (menu_entries[search_index].text[0] == key) {
            selection = menu_entries[search_index].target.record;
            break;
        }
        search_index++;
    }
    return selection;
}

#undef menu_entries
#undef menu_entry_count
#undef menu_boundary_names
