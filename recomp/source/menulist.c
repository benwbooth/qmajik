/* Paged record-selection list recovered from MAJIK.EXE. */

struct menu_list_entry {
    unsigned char key;
    char unused_01[59];
    void far *record;
};

struct menu_list_screen {
    char unused_0000[0x971];
    int display_mode;
    char unused_0973[0x18];
    int cursor_x;
    char unused_098d[0x10];
    int draw_context;
    char unused_099f[4];
    int cursor_y;
    char unused_09a5[4];
    int row_height;
    char unused_09ab[0x0a];
};

int menu_list_count;
char far *menu_list_names[16];
struct menu_list_entry menu_list_entries[16];

extern struct menu_list_screen far menu_list_screen;
extern char far menu_list_buffer[];
extern unsigned char far menu_list_last_key;

extern int copy_text(char far *destination, char far *source);
extern int append_text(char far *destination, char far *source);
extern int write_message_line(char far *message);
extern int read_key_code(void);
extern int read_and_echo_key(void);
extern int move_menu_cursor(int x, int y);
extern int format_menu_text(char far *destination,
                            char far *format, ...);
extern int text_length(char far *text);
extern int draw_menu_text(int context, char far *text);
extern char far *describe_menu_record(void far *record);
extern void prepare_menu_list(int limit);
extern void begin_menu_page(int limit);
extern void finish_menu_list(int limit);

char menu_list_open[1] = {0};
char menu_list_separator[1] = {0};
char menu_list_close[1] = {0};
char menu_list_more[1] = {0};
char menu_list_prompt[1] = {0};
char menu_list_entry_format[1] = {0};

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
        copy_text(menu_list_buffer, prompt);
        append_text(menu_list_buffer, menu_list_open);
        append_text(menu_list_buffer, menu_list_names[0]);
        append_text(menu_list_buffer, menu_list_separator);
        append_text(menu_list_buffer,
                    menu_list_names[menu_list_count - 1]);
        append_text(menu_list_buffer, menu_list_close);
        write_message_line(menu_list_buffer);
        key = (unsigned char)read_key_code();
        menu_list_last_key = key;
        draw_menu_text(menu_list_screen.draw_context,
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
            move_menu_cursor(
                menu_list_screen.cursor_x,
                (menu_list_screen.row_height / 2 + 5) * line++ +
                    menu_list_screen.cursor_y);
            format_menu_text(menu_list_buffer,
                             menu_list_entry_format,
                             &menu_list_entries[index].key);
            text_width = text_length(menu_list_buffer);
            draw_menu_text(menu_list_screen.draw_context,
                           menu_list_buffer);
            if (menu_list_entries[index].record == 0)
                break;
            format_menu_text(
                menu_list_buffer, menu_list_entry_format,
                describe_menu_record(menu_list_entries[index].record));
            text_width += text_length(menu_list_buffer);
            if (text_width > 56)
                menu_list_buffer[
                    text_length(menu_list_buffer) -
                    (text_width - 56) + 6] = 0;
            draw_menu_text(menu_list_screen.draw_context,
                           menu_list_buffer);
            ++index;
        }

        copy_text(menu_list_buffer, prompt);
        append_text(menu_list_buffer, menu_list_prompt);
        append_text(menu_list_buffer, menu_list_names[first_index]);
        append_text(menu_list_buffer, menu_list_separator);
        append_text(menu_list_buffer, menu_list_names[last_index]);
        if (menu_list_count > 15)
            append_text(menu_list_buffer, menu_list_more);
        append_text(menu_list_buffer, menu_list_close);
        write_message_line(menu_list_buffer);
        key = (unsigned char)read_and_echo_key();
        menu_list_last_key = key;
        draw_menu_text(menu_list_screen.draw_context,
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
