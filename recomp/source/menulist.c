#include "gstate.h"
/* Paged record-selection list recovered from MAJIK.EXE. */

/* One 64-byte menu slot of the caption block, seen as its selection key
   (the label's first character) plus the record it stands for. */
struct menu_list_entry {
    unsigned char key;
    char label_tail[59];
    void far *record;
};

/* View of the display setup block at 0x5_1940 (catalog 12), anchored on
   the video-class word the linker knows as display_mode. */
struct menu_list_screen {
    unsigned char setup_head[0x971];    /* glyph remap, layer table, view frame */
    int video_class;            /* 0x5_22b1: 0 CGA mono, 1 EGA/VGA, 2 CGA colour */
    void far *tile_images[6];   /* 0x5_22b3: tile images (the sixth is the box image) */
    int step_across;            /* 0x5_22cb: a square's pixel step across */
    unsigned char region_fields[6];     /* 0x5_22cd: region-square count and friends */
    int message_x;              /* 0x5_22d3 */
    int char_width;             /* 0x5_22d5: measured from "A", widened by one */
    unsigned char pen_spares[2];        /* 0x5_22d7 */
    int ring_colour;            /* 0x5_22d9 */
    int inner_colour;           /* 0x5_22db */
    int text_colour;            /* 0x5_22dd: the colour menu text draws in */
    unsigned char undecoded[2]; /* 0x5_22df */
    int second_colour;          /* 0x5_22e1 */
    int step_down;              /* 0x5_22e3: a square's pixel step down */
    unsigned char between_steps[4];     /* 0x5_22e5 */
    int char_height;            /* 0x5_22e9 */
    int run_limit;              /* 0x5_22eb */
    int third_colour;           /* 0x5_22ed */
    unsigned char trailing[6];  /* 0x5_22ef */
};

#ifdef QMAJIK_NATIVE_DATA_MENU
#define menu_list_count (*(int near *)((unsigned char near *)&nd005 + 3780))
#define menu_list_names \
    (*(char far * near (*)[16])((unsigned char near *)&nd005 + 3570))
#define menu_list_entries \
    (*(struct menu_list_entry near (*)[16])((unsigned char near *)&nd005 + 178))
#else
int menu_list_count;
char far *menu_list_names[16];
struct menu_list_entry menu_list_entries[16];
#endif

extern unsigned char display_mode;
extern char far shared_message_buffer[];
#define menu_list_screen                                             \
    (*(struct menu_list_screen far *)                                \
         ((unsigned char far *)&display_mode - 2417U))
#define menu_list_buffer shared_message_buffer
/* DGROUP+0x60: the one-character string the key echo draws through. */
#define menu_list_last_key \
    (*(unsigned char far *)(QMAJIK_GAME_DATA_BASE + 96U))

extern int strcpy(char far *destination, char far *source);
extern int strcat(char far *destination, char far *source);
extern int write_message_line(char far *message);
extern int read_key_code(void);
extern int read_and_echo_key(void);
extern int moveto(int x, int y);
extern int sprintf(char far *destination,
                            char far *format, ...);
extern int strlen(char far *text);
extern int draw_game_text();
extern char far *format_item_display_name();
#ifndef QMAJIK_MENU_TRANSLATION_UNIT
extern void prepare_menu_list(int limit);
extern void begin_menu_page(int limit);
extern void finish_menu_list(int limit);
#endif

#ifdef QMAJIK_NATIVE_DATA_MENU
#define menu_list_open ((char near *)&nd005 + 5085)
#define menu_list_separator ((char near *)&nd005 + 5088)
#define menu_list_close ((char near *)&nd005 + 5092)
#define menu_list_page_close ((char near *)&nd005 + 5134)
#define menu_list_more ((char near *)&nd005 + 5104)
#define menu_list_prompt ((char near *)&nd005 + 5086)
#define menu_list_entry_format ((char near *)&nd005 + 5101)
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
void far *select_menu_list_record(char far *prompt, int silent)
{
    int line;
    int last_index;
    int text_width;
    int limit;
    int interactive;
    void far *selected;
    unsigned char key;
    register int index;
    register int first_index;

    if (menu_list_count == 0)
        return 0;

    key = 0;
    interactive = 0;
    if (silent == 0) {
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
        key = '?';
    }

    first_index = 0;
    last_index = menu_list_count > 14 ? 14 : menu_list_count - 1;
    limit = menu_list_count > 15 ? 16 : menu_list_count + 1;
    prepare_menu_list(limit);

    while (key == '?') {
        begin_menu_page(limit);
        line = 1;
        interactive = 1;
        index = first_index;
        while (index < last_index + 1) {
            text_width = 0;
            moveto(
                menu_list_screen.step_across,
                (menu_list_screen.char_height / 2 + 5) * line++ +
                    menu_list_screen.step_down);
            sprintf(menu_list_buffer,
                             menu_list_entry_format,
                             &menu_list_entries[index].key);
            text_width = strlen(menu_list_buffer);
            draw_game_text(menu_list_screen.text_colour,
                           menu_list_buffer);
            if (menu_list_entries[index].record == 0)
                break;
            sprintf(
                menu_list_buffer, menu_list_entry_format,
                format_item_display_name(menu_list_entries[index].record));
            text_width += strlen(menu_list_buffer);
            if (text_width > 56)
                menu_list_buffer[
                    strlen(menu_list_buffer) -
                    (text_width - 56)] = 0;
            draw_game_text(menu_list_screen.text_colour,
                           menu_list_buffer);
            ++index;
        }

        strcpy(menu_list_buffer, prompt);
        strcat(menu_list_buffer, menu_list_prompt);
        strcat(menu_list_buffer, menu_list_names[first_index]);
        strcat(menu_list_buffer, menu_list_separator);
        strcat(menu_list_buffer, menu_list_names[last_index]);
        if (menu_list_count > 15)
            strcat(menu_list_buffer, menu_list_more);
        strcat(menu_list_buffer, menu_list_page_close);
        write_message_line(menu_list_buffer);
        key = (unsigned char)read_and_echo_key();
        menu_list_last_key = key;
        draw_game_text(menu_list_screen.text_colour,
                       &menu_list_last_key);

        if (key == 0x1b)
            break;
        if (key == ' ' && menu_list_count > 15) {
            {
                if (last_index + 14 <= menu_list_count - 1) {
                    last_index += 14;
                    first_index += 14;
                } else {
                    last_index = menu_list_count - 1;
                    first_index = last_index - 14;
                }
            }
        } else {
            if (key != '-' || menu_list_count <= 15)
                break;
            {
                if (first_index - 14 >= 0) {
                    first_index -= 14;
                    last_index -= 14;
                } else {
                    first_index = 0;
                    last_index = first_index + 14;
                }
            }
        }
        key = '?';
    }

    selected = 0;
    index = 0;
    while (index < menu_list_count) {
        if (menu_list_entries[index].key == key) {
            selected = menu_list_entries[index].record;
            break;
        }
        ++index;
    }
    if (interactive == 1)
        finish_menu_list(limit);
    return selected;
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
