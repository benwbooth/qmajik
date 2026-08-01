/* Keyed actor-selection menu recovered from MAJIK.EXE. */

struct selection_actor {
    char unused_00[8];
    unsigned int kind;
};

struct selection_entry {
    char key;
    char unused_01[59];
    struct selection_actor far *actor;
};

struct selection_definition {
    char unused_00;
    unsigned char marker;
    char unused_02[3];
    char far *name;
    char unused_09[24];
};

int selection_count;
char far *selection_labels[1];
struct selection_entry selection_entries[1];
extern struct selection_definition far selection_definitions[];
extern int far selection_x;
extern int far selection_y_base;
extern int far selection_y_step;
extern int far selection_color;
extern char far selection_key_echo;
extern char far selection_message[];

extern int copy_text(char far *destination, char far *source);
extern int append_text(char far *destination, char far *source);
extern void display_selection_message(char far *message);
extern int read_selection_key(void);
extern int draw_game_text(int color, char far *text);
extern void begin_selection_page(int limit);
extern void prepare_selection_page(int limit);
extern void finish_selection_page(int limit);
extern void position_selection_text(int x, int y);
extern int format_selection_text(char far *destination,
                                 char far *format, ...);

char selection_open[1] = {0};
char selection_separator[1] = {0};
char selection_close[1] = {0};
char selection_entry_format[1] = {0};
char selection_detail_format[1] = {0};

struct selection_actor far *select_actor_from_menu(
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

    copy_text(selection_message, prompt);
    append_text(selection_message, selection_open);
    append_text(selection_message, selection_labels[0]);
    append_text(selection_message, selection_separator);
    append_text(selection_message,
                selection_labels[selection_count - 1]);
    append_text(selection_message, selection_close);
    display_selection_message(selection_message);
    key = read_selection_key();
    selection_key_echo = key;
    draw_game_text(selection_color, &selection_key_echo);
    page_limit = selection_count > 15 ? 16 : selection_count + 1;

    while (key == '?') {
        begin_selection_page(page_limit);
        prepare_selection_page(page_limit);
        displayed = 1;

        for (index = 0; index < selection_count; ++index) {
            position_selection_text(
                selection_x,
                selection_y_base +
                    (selection_y_step / 2 + 5) * (index + 1));
            format_selection_text(
                selection_message, selection_entry_format,
                (char far *)&selection_entries[index]);
            draw_game_text(selection_color, selection_message);

            if (selection_entries[index].actor != 0) {
                result = selection_entries[index].actor;
                if ((result->kind & 0x8000) != 0) {
                    if (show_details != 0) {
                        format_selection_text(
                            selection_message, selection_detail_format,
                            selection_definitions[
                                result->kind & 0x7fff]
                                .name,
                            selection_definitions[
                                result->kind & 0x7fff]
                                .marker);
                    } else {
                        format_selection_text(
                            selection_message, selection_entry_format,
                            selection_definitions[
                                result->kind & 0x7fff]
                                .name);
                    }
                    draw_game_text(selection_color, selection_message);
                }
            }
        }

        copy_text(selection_message, prompt);
        append_text(selection_message, selection_open);
        append_text(selection_message, selection_labels[0]);
        append_text(selection_message, selection_separator);
        append_text(selection_message,
                    selection_labels[selection_count - 1]);
        append_text(selection_message, selection_close);
        display_selection_message(selection_message);
        key = read_selection_key();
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
