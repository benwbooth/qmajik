#include "gstate.h"
/* Keyed actor-selection menu recovered from MAJIK.EXE. */

/* Pool record view: the kind word's top bit says the low fifteen bits
   index the master variant table. */
struct selection_actor {
    struct selection_actor far *next;
    struct selection_actor far *previous;
    unsigned int kind;          /* +0x08 */
};

/* One 64-byte menu slot: the selection key (the label's first
   character) and the record it stands for. */
struct selection_entry {
    char key;
    char label_tail[59];
    struct selection_actor far *actor;
};

/* One 33-byte master-variant-table entry (0x4_CA50, catalog 7): the
   name pointer at +0x05 and the number the detail format prints. */
struct selection_definition {
    unsigned char opening;      /* +0x00 */
    unsigned char detail;       /* +0x01: printed as "%s (%d)" after the name */
    unsigned char undecoded[2]; /* +0x02 */
    unsigned char glyph;        /* +0x04 */
    char far *name;             /* +0x05 */
    unsigned char handler_fields[24];   /* +0x09: expiry flags, strength, handler,
                                           run tags (catalog 7) */
};

#ifdef QMAJIK_NATIVE_DATA_MENU
#define selection_count (*(int near *)((unsigned char near *)&nd005 + 3780))
#define selection_labels \
    (*(char far * near (*)[1])((unsigned char near *)&nd005 + 3570))
#define selection_entries \
    (*(struct selection_entry near (*)[1])((unsigned char near *)&nd005 + 178))
#else
int selection_count;
char far *selection_labels[1];
struct selection_entry selection_entries[1];
#endif
extern unsigned char video_class;
extern unsigned char master_variant_table_end;
extern char far shared_message_buffer[];
/* The master variant table, anchored on the public behind it. */
#define selection_definitions \
    ((struct selection_definition far *)(&master_variant_table_end - 4257U))
/* Display-block words (catalog 12): step across, text colour, step
   down, char height. */
#define selection_x (*(int far *)(&video_class + 26U))
#define selection_color (*(int far *)(&video_class + 44U))
#define selection_y_base (*(int far *)(&video_class + 50U))
#define selection_y_step (*(int far *)(&video_class + 56U))
/* DGROUP+0x60: the one-character string the key echo draws through. */
#define selection_key_echo \
    (*(char far *)(QMAJIK_GAME_DATA_BASE + 96U))
#define selection_message shared_message_buffer

extern int strcpy(char far *destination, char far *source);
extern int strcat(char far *destination, char far *source);
extern int write_message_line(char far *message);
extern int read_key_code(void);
extern int draw_game_text();
#ifndef QMAJIK_MENU_TRANSLATION_UNIT
extern void begin_selection_page(int limit);
extern void prepare_selection_page(int limit);
extern void finish_selection_page(int limit);
#endif

extern int moveto(int x, int y);
extern int sprintf(char far *destination,
                                 char far *format, ...);

#ifdef QMAJIK_NATIVE_DATA_MENU
#define selection_open ((char near *)&nd005 + 5085)
#define selection_separator ((char near *)&nd005 + 5088)
#define selection_close ((char near *)&nd005 + 5142)
#define selection_entry_format ((char near *)&nd005 + 5101)
#define selection_detail_format ((char near *)&nd005 + 5150)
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
struct selection_actor far *select_ability_from_menu(
    char far *prompt, int show_details)
{
    int displayed;
    int page_limit;
    struct selection_actor far *result;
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
    page_limit = selection_count > 15 ? 16 : selection_count + 1;

    while (key == '?') {
        begin_selection_page(page_limit);
        prepare_selection_page(page_limit);
        displayed = 1;

        for (index = 0; index < selection_count; ++index) {
            moveto(
                selection_x,
                selection_y_base +
                    (selection_y_step / 2 + 5) * (index + 1));
            sprintf(
                selection_message, selection_entry_format,
                (char far *)&selection_entries[index]);
            draw_game_text(selection_color, selection_message);

            if (selection_entries[index].actor != 0) {
                result = selection_entries[index].actor;
                if ((result->kind & 0x8000) != 0) {
                    if (show_details != 0) {
                        sprintf(
                            selection_message, selection_detail_format,
                            selection_definitions[
                                result->kind & 0x7fff]
                                .name,
                            selection_definitions[
                                result->kind & 0x7fff]
                                .detail);
                    } else {
                        sprintf(
                            selection_message, selection_entry_format,
                            selection_definitions[
                                result->kind & 0x7fff]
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

    result = 0;
    for (search = 0; search < selection_count; ++search) {
        if (selection_entries[search].key == key) {
            result = selection_entries[search].actor;
            break;
        }
    }

    if (displayed == 1)
        finish_selection_page(page_limit);
    return result;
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
