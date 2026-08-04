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
extern unsigned char display_mode;
extern char far shared_message_buffer[];
#define menu_metrics                                          \
    (*(struct menu_metrics far *)                             \
          ((unsigned char far *)&display_mode - 2417U))
#define menu_text_buffer shared_message_buffer
extern unsigned char far nd005;
#define menu_entries ((struct menu_entry far *)(&nd005 + 178))
#define menu_entry_count (*(int far *)(&nd005 + 3780))
#define menu_boundary_names ((char far * far *)(&nd005 + 3570))

extern void cleardevice(void);
extern void draw_layered_viewport_border(void);
extern char far *format_item_display_name();
extern int sprintf(char far *destination, char far *format, ...);
extern void draw_game_text_at(int column, int row, int line, char far *text);
extern int strcpy(char far *destination, char far *source);
extern int strcat(char far *destination, char far *source);
extern int write_message_line(char far *text);
extern int read_and_echo_key(void);

#ifdef QMAJIK_NATIVE_DATA_C1BBC
#define menu_line_format ((char near *)&nd007 + 76)
#define menu_prompt_separator ((char near *)&nd007 + 81)
#define menu_range_separator ((char near *)&nd007 + 84)
#define menu_more_marker ((char near *)&nd007 + 88)
#define menu_prompt_suffix ((char near *)&nd007 + 126)
#else
static char menu_line_format[] = "menu line";
static char menu_prompt_separator[] = "separator";
static char menu_range_separator[] = "range";
static char menu_more_marker[] = "more";
static char menu_prompt_suffix[] = "suffix";
#endif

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
        cleardevice();
        draw_layered_viewport_border();
        row_number = 1;
        entry_index = first_entry;
        while (entry_index < last_entry + 1) {
            if (menu_entries[entry_index].value != 0) {
                sprintf(menu_text_buffer, menu_line_format,
                        (char far *)&menu_entries[entry_index],
                        format_item_display_name(
                            menu_entries[entry_index].value));
                draw_game_text_at(menu_metrics.column, menu_metrics.row,
                                  (menu_metrics.line_height / 2 + 5) *
                                      row_number++ + menu_metrics.line_origin,
                                  menu_text_buffer);
            }
            entry_index++;
        }

        strcpy(menu_text_buffer, prompt);
        strcat(menu_text_buffer, menu_prompt_separator);
        strcat(menu_text_buffer, menu_boundary_names[first_entry]);
        strcat(menu_text_buffer, menu_range_separator);
        strcat(menu_text_buffer, menu_boundary_names[last_entry]);
        if (menu_entry_count > 14)
            strcat(menu_text_buffer, menu_more_marker);
        strcat(menu_text_buffer, menu_prompt_suffix);
        write_message_line(menu_text_buffer);
        key = read_and_echo_key();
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

#undef menu_entries
#undef menu_entry_count
#undef menu_boundary_names
