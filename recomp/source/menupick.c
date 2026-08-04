/* Paginated keyed-object menu recovered from MAJIK.EXE. */

/* One 64-byte menu slot at nd005+0xb2: the selection letter opens a
   nul-terminated label, and the listed record's pointer closes the
   slot. */
struct menu_entry {
    unsigned char key;              /* selection letter, first character of the label */
    char label_tail[59];            /* the rest of the label text */
    void far *value;                /* +0x3c the record the entry stands for */
};

/* Partial view of the display setup block; display_mode sits at
   0x5_22B1 and 0x971 back from it is the block base 0x5_1940
   (catalog 12). */
struct menu_display_setup {
    char setup_head[0x98b];
    int step_across;                /* +0x98b square's pixel step across (0x5_22CB) */
    char region_and_colours[0x10];  /* +0x98d region squares, message x, character width, ring/inner colours */
    int text_colour;                /* +0x99d the text colour word (0x5_22DD) */
    char second_colour_words[4];    /* +0x99f; the second text colour sits at +0x9a1 (0x5_22E1) */
    int step_down;                  /* +0x9a3 square's pixel step down (0x5_22E3) */
    char spare_words[4];            /* +0x9a5 purpose not recovered */
    int char_height;                /* +0x9a9 measured character height (0x5_22E9) */
};

extern struct menu_entry menu_entries[];
extern int menu_entry_count;
extern char far *menu_boundary_names[];
extern unsigned char display_mode;
extern char far shared_message_buffer[];
#define menu_display                                          \
    (*(struct menu_display_setup far *)                       \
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
extern void draw_game_text_at(int colour, int across, int down, char far *text);
extern int strcpy(char far *destination, char far *source);
extern int strcat(char far *destination, char far *source);
extern int write_message_line(char far *text);
extern int read_and_echo_key(void);

/* The linked prompt pieces read, in the original data: "%s%s", " [",
   " - ", ", <SPACE> next page, - previous page,", and " <ESC> ] ". */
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

/* Draw the collected menu entries a page at a time (entries first
   through last, paged by fourteen with SPACE and '-'), prompt with the
   page's first and last selection letters, and return the record whose
   letter was pressed -- null when none matches or ESC backed out. */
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
                /* The label (starting at its selection letter), then
                   the record's display name. */
                sprintf(menu_text_buffer, menu_line_format,
                        (char far *)&menu_entries[entry_index],
                        format_item_display_name(
                            menu_entries[entry_index].value));
                /* Successive lines sit half a character height plus
                   five pixels apart, one square step down the page. */
                draw_game_text_at(menu_display.text_colour, menu_display.step_across,
                                  (menu_display.char_height / 2 + 5) *
                                      row_number++ + menu_display.step_down,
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
