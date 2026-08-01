/* Status-panel and text-input helpers recovered from MAJIK.EXE. */

typedef struct file_record {
    short level;
    unsigned flags;
    char descriptor;
    unsigned char hold;
    short buffer_size;
    unsigned char far *buffer;
    unsigned char far *current;
    unsigned temporary;
    short token;
} FILE;

extern FILE far *fopen(char far *path, char far *mode);
extern int _fgetc(FILE far *file);
extern int fgetc(FILE far *file);
extern int fclose(FILE far *file);

struct actor_record;

struct shared_panel_record {
    char unused_0000[0x0e];
    int panel_column;
    char unused_0010[0x50];
    char last_key;
    char unused_0061[0x9f];
    void far *cursor_save;
    char unused_0104[0x1a];
    unsigned int time_value;
    char unused_0120[0x15];
    struct actor_record far *current_actor;
};

struct display_constants_record {
    char unused_0000[0x0e];
    int panel_column;
    char unused_0010[0x97b];
    unsigned int cell_width;
    char unused_098d[8];
    int origin_x;
    char unused_0997[6];
    int text_color;
    char unused_099f[0x0a];
    int cell_height;
};

struct status_record {
    char unused_00[9];
    unsigned char literacy;
    char unused_0a[6];
    int hit_points;
    char unused_12[1];
    unsigned char mana;
    unsigned long energy_points;
    char unused_18[3];
    unsigned char armor_base;
};

struct actor_record {
    char unused_00[0x14];
    struct status_record far *status;
    char unused_18[0x10];
    unsigned char level;
};

struct text_input_state_record {
    char unused_00[0x14];
    int length;
};

extern struct shared_panel_record shared_panel;
extern struct display_constants_record display_constants;
extern struct text_input_state_record text_input_state;
extern char far message_buffer[];
extern void clear_panel_line(int column, int count);
extern void move_graphics_cursor(int x, int y);
extern void format_message(char far *destination, char far *format, ...);
extern void draw_message_text(int color, char far *message);
extern int calculate_armor_class(struct actor_record far *actor,
                                 int effect_kind, int base);
extern int graphics_cursor_y(void);
extern int graphics_cursor_x(void);
extern int read_routed_key(void);
extern void draw_single_character(int color, int x, int y, char far *text);
extern void erase_graphics_character(int x, int y, void far *saved,
                                     int zero);
extern int parse_number(unsigned char far *text);
extern int decode_rumor(char far *text);

char rumor_buffer[123] = {0};
static char hit_points_format[] = "HPS:%d";
static char energy_points_format[] = "EPS:%lu";
static char level_format[] = "LEV:%d";
static char armor_format[] = "AC:%d";
static char mana_format[] = "MANA:%d";
static char time_format[] = "TIME:%u";
static char no_rumors_text[] = "no rumors today";
static char rumors_file_name[] = "rumors.h";
static char read_mode[] = "r";
static char unintelligible_text[] = "it is unintelligable";
static char decoded_rumor_text[] = "you decode it, it says:";

int draw_hit_points(struct actor_record far *actor)
{
    clear_panel_line(shared_panel.panel_column +
                         display_constants.panel_column,
                     2);
    move_graphics_cursor((shared_panel.panel_column +
                          display_constants.panel_column) *
                             display_constants.cell_width,
                         (display_constants.cell_height / 2 + 5) * 2);
    format_message(message_buffer, hit_points_format,
                   actor->status->hit_points);
    draw_message_text(display_constants.text_color, message_buffer);
    return 0;
}

int draw_energy_points(struct actor_record far *actor)
{
    clear_panel_line(shared_panel.panel_column +
                         display_constants.panel_column,
                     3);
    move_graphics_cursor((shared_panel.panel_column +
                          display_constants.panel_column) *
                             display_constants.cell_width,
                         (display_constants.cell_height / 2 + 5) * 3);
    format_message(message_buffer, energy_points_format,
                   actor->status->energy_points);
    draw_message_text(display_constants.text_color, message_buffer);
    return 0;
}

int draw_level(struct actor_record far *actor)
{
    clear_panel_line(shared_panel.panel_column +
                         display_constants.panel_column,
                     4);
    move_graphics_cursor((shared_panel.panel_column +
                          display_constants.panel_column) *
                             display_constants.cell_width,
                         (display_constants.cell_height / 2 + 5) * 4);
    format_message(message_buffer, level_format, actor->level);
    draw_message_text(display_constants.text_color, message_buffer);
    return 0;
}

int draw_armor_class(struct actor_record far *actor)
{
    clear_panel_line(shared_panel.panel_column +
                         display_constants.panel_column,
                     5);
    move_graphics_cursor((shared_panel.panel_column +
                          display_constants.panel_column) *
                             display_constants.cell_width,
                         (display_constants.cell_height / 2 + 5) * 5);
    format_message(message_buffer, armor_format,
                   calculate_armor_class(actor, 0x40a,
                                         actor->status->armor_base));
    draw_message_text(display_constants.text_color, message_buffer);
    return 0;
}

int draw_mana(struct actor_record far *actor)
{
    clear_panel_line(shared_panel.panel_column +
                         display_constants.panel_column,
                     6);
    move_graphics_cursor((shared_panel.panel_column +
                          display_constants.panel_column) *
                             display_constants.cell_width,
                         (display_constants.cell_height / 2 + 5) * 6);
    format_message(message_buffer, mana_format, actor->status->mana);
    draw_message_text(display_constants.text_color, message_buffer);
    return 0;
}

int draw_time(struct actor_record far *actor)
{
    clear_panel_line(shared_panel.panel_column +
                         display_constants.panel_column,
                     7);
    move_graphics_cursor((shared_panel.panel_column +
                          display_constants.panel_column) *
                             display_constants.cell_width,
                         (display_constants.cell_height / 2 + 5) * 7);
    format_message(message_buffer, time_format, shared_panel.time_value);
    draw_message_text(display_constants.text_color, message_buffer);
    return 0;
}

char far *read_text_input(char far *text)
{
    register int index;
    register int cursor_y;
    int key;
    int cursor_x;

    cursor_y = graphics_cursor_y();
    index = 0;
    text[index] = '\0';
    do {
        cursor_x = graphics_cursor_x();
        key = read_routed_key();
        switch (key) {
        case 0x0d:
        case 0x1b:
            text[index] = '\0';
            break;
        case 8:
            --index;
            if (index >= 0) {
                move_graphics_cursor(cursor_x - display_constants.origin_x + 1,
                                     cursor_y);
                erase_graphics_character(graphics_cursor_x(), cursor_y,
                                         shared_panel.cursor_save, 0);
                --text_input_state.length;
            } else {
                index = 0;
            }
            break;
        default:
            text[index] = (char)key;
            ++index;
            shared_panel.last_key = (char)key;
            draw_single_character(display_constants.text_color,
                                  cursor_x, cursor_y,
                                  &shared_panel.last_key);
            move_graphics_cursor(display_constants.origin_x + cursor_x - 1,
                                 cursor_y);
            ++text_input_state.length;
        }
    } while (key != 0x1b && key != 0x0d);
    return text;
}

int read_and_echo_key(void)
{
    register int cursor_x;
    register int cursor_y;
    int key;

    cursor_y = graphics_cursor_y();
    cursor_x = graphics_cursor_x();
    key = read_routed_key();
    if (key != 0x1b) {
        shared_panel.last_key = (char)key;
        draw_single_character(display_constants.text_color,
                              cursor_x, cursor_y,
                              &shared_panel.last_key);
    }
    return key;
}

char far *show_random_rumor(void)
{
    FILE *file;
    int rumor_count;
    int selected_rumor;
    int character;
    char count_text[8];
    char far *rumor_text;
    char far *default_text;
    register int index;
    register int line;

    default_text = no_rumors_text;
    file = fopen(rumors_file_name, read_mode);
    if (file == 0)
        return default_text;

    rumor_text = rumor_buffer;
    character = (--file->level >= 0)
                    ? (unsigned char)(++file->current)[-1]
                    : _fgetc(file);
    while (character == ' ')
        character = fgetc(file);

    index = 0;
    while (character != '\n') {
        count_text[index] = (char)character;
        ++index;
        character = fgetc(file);
    }
    count_text[index] = '\0';
    rumor_count = parse_number(count_text);
    selected_rumor = random_below(rumor_count);

    for (line = 0; line < selected_rumor; ++line) {
        index = 0;
        character = (--file->level >= 0)
                        ? (unsigned char)(++file->current)[-1]
                        : _fgetc(file);
        while (character != '\n') {
            rumor_buffer[index] = (char)character;
            ++index;
            character = fgetc(file);
        }
        rumor_buffer[index] = '\0';
    }
    decode_rumor(rumor_buffer);
    fclose(file);
    return rumor_text;
}

int parse_number(unsigned char far *text)
{
    register unsigned int digit;
    register unsigned int result;
    unsigned int base;

    result = 0;
    base = 10;
    if (text[0] == '0' && text[1] == 'x') {
        base = 16;
        text += 2;
    }
    while (*text != '\0') {
        digit = *text;
        if (digit > 0x2f && digit < 0x3a) {
            digit -= 0x30;
        } else {
            digit &= 0xdf;
            if (digit > 0x40 && digit < 0x47)
                digit -= 0x37;
            else
                return 0;
        }
        result *= base;
        result += digit;
        ++text;
    }
    return result;
}

int show_rumor_event(struct actor_record far *actor)
{
    if (shared_panel.current_actor->status->literacy < 14 &&
        random_below(20) < 10) {
        display_message(unintelligible_text);
    } else {
        display_message(decoded_rumor_text);
        display_message(show_random_rumor());
    }
    return 0;
}

int decode_rumor(char far *text)
{
    register int index;
    register int value;

    for (index = 0; text[index] != '\0'; ++index) {
        if ((unsigned char)text[index] >= 'A') {
            value = (unsigned char)text[index] - 'A';
            value = value - 13;
            if (value < 0)
                value = value + 58;
            text[index] = (char)(value + 'A');
        }
    }
    return 0;
}
