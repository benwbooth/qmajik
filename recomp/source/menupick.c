/* Paginated keyed-object menu recovered from MAJIK.EXE. */

struct menu_entry {
    unsigned char key;
    char unused_01[59];
    void far *value;
};

struct menu_metrics {
    char unused_000[0x98b];
    int row;
    char unused_98d[0x10];
    int column;
    char unused_99f[4];
    int line_origin;
    char unused_9a5[4];
    int line_height;
};

extern struct menu_entry menu_entries[];
extern int menu_entry_count;
extern char far *menu_boundary_names[];
extern struct menu_metrics menu_metrics;
extern char far menu_text_buffer[];

extern void begin_menu_display(void);
extern void clear_menu_display(void);
extern char far *menu_value_name(void far *value);
extern void format_menu_text(char far *destination, char far *format,
                             char far *key_text, char far *value_name);
extern void draw_menu_text(int column, int row, int line, char far *text);
extern void copy_menu_text(char far *destination, char far *source);
extern void append_menu_text(char far *destination, char far *source);
extern void show_menu_prompt(char far *text);
extern int read_menu_key(void);

static char menu_line_format[] = "menu line";
static char menu_prompt_separator[] = "separator";
static char menu_range_separator[] = "range";
static char menu_more_marker[] = "more";
static char menu_prompt_suffix[] = "suffix";

void far *pick_menu_object(char far *prompt)
{
    int search_index;
    int entry_index;
    int row_number;
    void far *result;
    unsigned char key;
    register int first_entry;
    register int last_entry;

    if (menu_entry_count == 0)
        return 0;

    key = 0;
    first_entry = 0;
    last_entry = menu_entry_count > 14 ? 14 : menu_entry_count - 1;

    while (key != 0x1b) {
        begin_menu_display();
        clear_menu_display();
        row_number = 1;
        entry_index = first_entry;
        while (entry_index < last_entry + 1) {
            if (menu_entries[entry_index].value != 0) {
                format_menu_text(menu_text_buffer, menu_line_format,
                                 (char far *)&menu_entries[entry_index],
                                 menu_value_name(menu_entries[entry_index].value));
                draw_menu_text(menu_metrics.column, menu_metrics.row,
                               (menu_metrics.line_height / 2 + 5) *
                                   row_number++ + menu_metrics.line_origin,
                               menu_text_buffer);
            }
            entry_index++;
        }

        copy_menu_text(menu_text_buffer, prompt);
        append_menu_text(menu_text_buffer, menu_prompt_separator);
        append_menu_text(menu_text_buffer, menu_boundary_names[first_entry]);
        append_menu_text(menu_text_buffer, menu_range_separator);
        append_menu_text(menu_text_buffer, menu_boundary_names[last_entry]);
        if (menu_entry_count > 14)
            append_menu_text(menu_text_buffer, menu_more_marker);
        append_menu_text(menu_text_buffer, menu_prompt_suffix);
        show_menu_prompt(menu_text_buffer);
        key = read_menu_key();
        if (key == 0x1b)
            break;
        if (key == ' ' && menu_entry_count > 14) {
            if (last_entry + 14 <= menu_entry_count - 1) {
                last_entry += 14;
                first_entry += 14;
            }
            else {
                last_entry = menu_entry_count - 1;
                first_entry = last_entry - 14;
            }
        }
        else if (key == '-' && menu_entry_count > 14) {
            if (first_entry - 14 >= 0) {
                first_entry -= 14;
                last_entry -= 14;
            }
            else {
                first_entry = 0;
                last_entry = first_entry + 14;
            }
        }
        else
            break;
    }

    result = 0;
    search_index = 0;
    while (search_index < menu_entry_count) {
        if (menu_entries[search_index].key == key) {
            result = menu_entries[search_index].value;
            break;
        }
        search_index++;
    }
    return result;
}
