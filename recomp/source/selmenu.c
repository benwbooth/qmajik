#include "qapi.h"
#include "gstate.h"
#include "effects.h"
#include "menus.h"
/* Keyed actor-selection menu recovered from MAJIK.EXE. */

#ifdef QMAJIK_NATIVE_DATA_MENU
#define selection_count \
    QMAJIK_MENU_LIST_COUNT_NEAR(menu_display_data)
#define selection_labels \
    (*(char far * near (*)[1]) \
         ((unsigned char near *)&menu_display_data + \
          QMAJIK_MENU_LABEL_DATA_OFFSET))
#define selection_entries \
    (*(qmajik_menu_entry near (*)[1]) \
         ((unsigned char near *)&menu_display_data + \
          QMAJIK_MENU_ENTRY_DATA_OFFSET))
#else
int selection_count;
char far *selection_labels[1];
qmajik_menu_entry selection_entries[1];
#endif
extern unsigned char video_class;
extern unsigned char master_variant_table_end;
extern char far shared_message_buffer[];
/* The master variant table, anchored on the public behind it. */
#define selection_definitions \
    ((qmajik_action_definition far *) \
         (&master_variant_table_end - \
          QMAJIK_MASTER_VARIANT_TABLE_BACK_OFFSET))
#define SELECTION_DEFINITION_DETAIL(definition) \
    ((definition)->definition_parameters[QMAJIK_ACTION_DETAIL_PARAMETER_INDEX])
/* Display-block words (catalog 12): step across, text colour, step
   down, char height. */
#define selection_screen \
    (*(qmajik_display_runtime far *) \
         ((unsigned char far *)&video_class - \
          QMAJIK_DISPLAY_SETUP_PREFIX_BYTES))
#define selection_x selection_screen.cell_width
#define selection_color selection_screen.text_colour
#define selection_y_base selection_screen.cell_height
#define selection_y_step selection_screen.character_height
/* DGROUP+0x60: the one-character string the key echo draws through. */
#define selection_key_echo shared_game_state.glyph_echo.bytes[0]
#define selection_message shared_message_buffer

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
extern int draw_game_text();
#endif
#ifndef QMAJIK_MENU_TRANSLATION_UNIT
#ifndef __clang__
extern void begin_selection_page(int limit);
#endif
#ifndef __clang__
extern void prepare_selection_page(int limit);
#endif
#ifndef __clang__
extern void finish_selection_page(int limit);
#endif
#endif

#ifndef __clang__
extern int moveto(int x, int y);
#endif
#ifndef __clang__
extern int sprintf(char far *destination,
                                 char far *format, ...);
#endif

enum ability_selection_rule {
    QMAJIK_SELECTION_COMPACT_ENTRY_LIMIT = 15,
    QMAJIK_SELECTION_FULL_PAGE_LIMIT = 16,
    QMAJIK_SELECTION_ROW_PADDING = 5,
    QMAJIK_SELECTION_OPEN_OFFSET = 5085,
    QMAJIK_SELECTION_SEPARATOR_OFFSET = 5088,
    QMAJIK_SELECTION_ENTRY_FORMAT_OFFSET = 5101,
    QMAJIK_SELECTION_CLOSE_OFFSET = 5142,
    QMAJIK_SELECTION_DETAIL_FORMAT_OFFSET = 5150
};

#ifdef QMAJIK_NATIVE_DATA_MENU
#define selection_open \
    ((char near *)&menu_display_data + QMAJIK_SELECTION_OPEN_OFFSET)
#define selection_separator \
    ((char near *)&menu_display_data + QMAJIK_SELECTION_SEPARATOR_OFFSET)
#define selection_close \
    ((char near *)&menu_display_data + QMAJIK_SELECTION_CLOSE_OFFSET)
#define selection_entry_format \
    ((char near *)&menu_display_data + QMAJIK_SELECTION_ENTRY_FORMAT_OFFSET)
#define selection_detail_format \
    ((char near *)&menu_display_data + QMAJIK_SELECTION_DETAIL_FORMAT_OFFSET)
#else
char selection_open[] = " [";
char selection_separator[] = " - ";
char selection_close[] = " ? esc]";
char selection_entry_format[] = "%s";
char selection_detail_format[1] = {0};
#endif

/* Show the "[a - x ? esc]" prompt for the current selection list and
   read the pick; '?' draws the full page. Entries whose record kind has
   the top bit set also print the master-variant name, with its detail
   number when show_details asks ("%s (%d)"). Answers the picked entry's
   record, or null. */
qmajik_pool_record far *select_ability_from_menu(
    char far *prompt, int show_details)
{
    int displayed;
    int page_limit;
    qmajik_pool_record far *selected_actor;
    char key;
    register int index;
    register int search;

    displayed = 0;
    if (selection_count == 0)
        return 0;

    strcpy(selection_message, prompt);
    strcat(selection_message, selection_open);
    strcat(selection_message, selection_labels[0]);
    strcat(selection_message, selection_separator);
    strcat(selection_message,
                selection_labels[selection_count - 1]);
    strcat(selection_message, selection_close);
    write_message_line(selection_message);
    key = read_key_code();
    selection_key_echo = key;
    draw_game_text(selection_color, &selection_key_echo);
    page_limit = selection_count > QMAJIK_SELECTION_COMPACT_ENTRY_LIMIT
        ? QMAJIK_SELECTION_FULL_PAGE_LIMIT : selection_count + 1;

    while (key == '?') {
        begin_selection_page(page_limit);
        prepare_selection_page(page_limit);
        displayed = 1;

        for (index = 0; index < selection_count; ++index) {
            moveto(
                selection_x,
                selection_y_base +
                    (selection_y_step / 2 + QMAJIK_SELECTION_ROW_PADDING) *
                        (index + 1));
            sprintf(
                selection_message, selection_entry_format,
                (char far *)&selection_entries[index]);
            draw_game_text(selection_color, selection_message);

            if (selection_entries[index].target.record != 0) {
                selected_actor = selection_entries[index].target.record;
                if ((selected_actor->kind & QMAJIK_MASTER_VARIANT_MARK) != 0) {
                    if (show_details != 0) {
                        sprintf(
                            selection_message, selection_detail_format,
                            selection_definitions[
                                selected_actor->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK]
                                .name,
                            SELECTION_DEFINITION_DETAIL(
                                &selection_definitions[
                                    selected_actor->kind &
                                    QMAJIK_MASTER_VARIANT_INDEX_MASK]));
                    } else {
                        sprintf(
                            selection_message, selection_entry_format,
                            selection_definitions[
                                selected_actor->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK]
                                .name);
                    }
                    draw_game_text(selection_color, selection_message);
                }
            }
        }

        strcpy(selection_message, prompt);
        strcat(selection_message, selection_open);
        strcat(selection_message, selection_labels[0]);
        strcat(selection_message, selection_separator);
        strcat(selection_message,
                    selection_labels[selection_count - 1]);
        strcat(selection_message, selection_close);
        write_message_line(selection_message);
        key = read_key_code();
        selection_key_echo = key;
        draw_game_text(selection_color, &selection_key_echo);
    }

    selected_actor = 0;
    for (search = 0; search < selection_count; ++search) {
        if (selection_entries[search].text[0] == key) {
            selected_actor = selection_entries[search].target.record;
            break;
        }
    }

    if (displayed == 1)
        finish_selection_page(page_limit);
    return selected_actor;
}

#ifdef QMAJIK_NATIVE_DATA_MENU
#undef selection_detail_format
#undef selection_entry_format
#undef selection_close
#undef selection_separator
#undef selection_open
#undef selection_entries
#undef selection_labels
#undef selection_count
#endif


#undef selection_message
#undef selection_key_echo
#undef selection_y_step
#undef selection_y_base
#undef selection_color
#undef selection_x
#undef selection_definitions
#undef SELECTION_DEFINITION_DETAIL
#undef selection_screen
