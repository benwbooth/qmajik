/* Message-area helpers and fatal-message wrappers recovered from MAJIK.EXE. */

struct display_constants_record {
    char unused_0000[0x16];
    int mode_flag;
    char unused_0018[0x959];
    int double_text_width;
    char unused_0973[0x18];
    int cell_width;
    int panel_width_multiplier;
    char unused_098f[4];
    int origin_x;
    char unused_0995[8];
    int text_color;
    char unused_099f[4];
    int row_height;
    char unused_09a5[4];
    int cell_height;
    int columns;
};

struct game_display_state_record {
    char unused_0000[0x0c];
    int panel_row;
    int panel_limit;
    char unused_0010[0xf0];
    void far *fill_pattern;
    void far *background_pattern;
    char unused_0108[0x31];
    int message_line;
};

extern struct display_constants_record display_constants;
extern struct game_display_state_record game_display_state;

extern void draw_block(int left, int top, void far *pattern, int border);
extern void scroll_block(int left, int top, int right, int bottom,
                         void far *pattern);
extern void move_graphics_cursor(int x, int y);
extern void draw_message_text(int color, char far *text);
extern int read_routed_key(void);
extern int far_string_length(char far *text);
extern char far *far_string_copy(char far *destination, char far *source);
extern void select_runtime_mode(int mode);
extern int random_word(void);
extern char group_error_buffer[];
extern void format_group_error(char far *destination, char far *format,
                               char far *name);
extern void shut_down_graphics(void);
extern void terminate_program(int status);

struct msgutil_state_record {
    int direction_order[10];
    int last_message_length;
    char far *fatal_message_one;
    char far *fatal_message_two;
    char far *fatal_message_three;
    char far *cell_group_error_message;
    char far *cell_object_group_error_message;
    char far *misc_group_error_message;
    int secondary_order[10];
    char unused_0042[10];
};

char fatal_text_one[] = "You run into the wall!";
char fatal_text_two[] = "The door is closed!";
char fatal_text_three[] = "A trap went off!";
char cell_group_error_text[] = "noMa";
char cell_object_group_error_text[] = "noMi";
char misc_group_error_text[] = "noMm";

struct msgutil_state_record msgutil_state = {
    {0, 2, 3, 6, 1, 5, 9, 4, 7, 8},
    0,
    fatal_text_one,
    fatal_text_two,
    fatal_text_three,
    cell_group_error_text,
    cell_object_group_error_text,
    misc_group_error_text,
    {5, 6, 9, 8, 3, 1, 7, 2, 1, 4},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0}
};

int clear_message_area(void)
{
    register int row;
    register int column;

    for (row = 0; row < 5; ++row) {
        for (column = 0; column < display_constants.columns; ++column) {
            draw_block(display_constants.origin_x * column +
                           display_constants.origin_x,
                       (game_display_state.panel_row + 1) *
                               display_constants.cell_height +
                           (display_constants.cell_height / 2 + 5) * row,
                       game_display_state.fill_pattern, 0);
        }
    }
    game_display_state.message_line = 0;
    return 0;
}

int scroll_message_area(void)
{
    register int column;
    register int length;

    if (display_constants.mode_flag != 0) {
        do {
            move_graphics_cursor(
                display_constants.origin_x,
                (game_display_state.panel_row + 1) *
                        display_constants.row_height +
                    (display_constants.cell_height / 2 + 5) * 4);
            draw_message_text(display_constants.text_color,
                              "<spacebar for more>");
        } while (read_routed_key() != 0x20);
        clear_message_area();
    } else {
        --game_display_state.message_line;
        scroll_block(0,
                     display_constants.cell_height / 2 +
                         (game_display_state.panel_row + 1) *
                             display_constants.row_height + 5,
                     display_constants.cell_width *
                         display_constants.panel_width_multiplier,
                     (game_display_state.panel_row + 1) *
                             display_constants.row_height +
                         (display_constants.cell_height / 2 + 5) * 5 - 2,
                     game_display_state.background_pattern);
        draw_block(0,
                   (game_display_state.panel_row + 1) *
                       display_constants.row_height,
                   game_display_state.background_pattern, 0);
        length = msgutil_state.last_message_length;
        if (display_constants.double_text_width == 2)
            length = length << 1;
        for (column = 0; column < length + 3; ++column) {
            draw_block(display_constants.origin_x * column +
                           display_constants.origin_x,
                       (game_display_state.panel_row + 1) *
                               display_constants.row_height +
                           (display_constants.cell_height / 2 + 5) * 4,
                       game_display_state.fill_pattern, 0);
        }
    }
    return 0;
}

int draw_repeated_cell(int column, int row)
{
    register int index;
    register int limit;

    limit = display_constants.columns;
    if (game_display_state.panel_limit <= column &&
        display_constants.columns == 0x35)
        limit = 0x3e;
    for (index = 0; column * 2 + index < limit; ++index) {
        draw_block(display_constants.cell_width * column +
                       display_constants.origin_x +
                       display_constants.origin_x * index,
                   (display_constants.cell_height / 2 + 5) * row,
                   game_display_state.fill_pattern, 0);
    }
    return 0;
}

int write_message_line(char far *text)
{
    register int index;
    char continuation[90];

    continuation[0] = '\0';
    if (far_string_length(text) >= game_display_state.panel_limit) {
        for (index = game_display_state.panel_limit; index > 0; --index) {
            if (text[index] == ' ') {
                continuation[0] = '\0';
                far_string_copy(continuation, text + index);
                text[index] = '\0';
                break;
            }
        }
    }
    if (display_constants.mode_flag != 0) {
        if (game_display_state.message_line == 4)
            scroll_message_area();
    } else if (game_display_state.message_line == 5) {
        scroll_message_area();
    }
    move_graphics_cursor(
        display_constants.origin_x,
        (game_display_state.panel_row + 1) * display_constants.row_height +
            (display_constants.cell_height / 2 + 5) *
                game_display_state.message_line);
    draw_message_text(display_constants.text_color, text);
    ++game_display_state.message_line;
    msgutil_state.last_message_length = far_string_length(text);
    if (msgutil_state.last_message_length >= game_display_state.panel_limit)
        msgutil_state.last_message_length = game_display_state.panel_limit - 1;
    if (continuation[0] == '\0')
        return 0;
    if (display_constants.mode_flag != 0) {
        if (game_display_state.message_line == 4)
            scroll_message_area();
    } else if (game_display_state.message_line == 5) {
        scroll_message_area();
    }
    move_graphics_cursor(
        display_constants.origin_x,
        (game_display_state.panel_row + 1) * display_constants.row_height +
            (display_constants.cell_height / 2 + 5) *
                game_display_state.message_line);
    draw_message_text(display_constants.text_color, continuation);
    ++game_display_state.message_line;
    msgutil_state.last_message_length = far_string_length(continuation);
    return 0;
}

int show_fatal_message_one(void)
{
    select_runtime_mode(5);
    write_message_line(msgutil_state.fatal_message_one);
    return 0;
}

int show_fatal_message_two(void)
{
    select_runtime_mode(5);
    write_message_line(msgutil_state.fatal_message_two);
    return 0;
}

int show_fatal_message_three(void)
{
    write_message_line(msgutil_state.fatal_message_three);
    return 0;
}

int show_generic_fatal_message(void)
{
    select_runtime_mode(1);
    write_message_line("it's cursed and can't be removed");
    return 1;
}

int random_below(int upper)
{
    long value;

    if (upper == 0)
        return 1;
    value = random_word();
    return (int)(value % upper) + 1;
}

int random_centered(int base, int width)
{
    return random_below(width) + base - width / 2;
}

int initialize_words(int far *record, int value_4, int value_8,
                     int value_9, int value_7, int value_5)
{
    record[4] = value_4;
    record[8] = value_8;
    record[9] = value_9;
    record[7] = value_7;
    record[5] = value_5;
    record[1] = 0;
    record[0] = 0;
    record[3] = 0;
    record[2] = 0;
    return 0;
}

int report_cell_group_failure(char far *name)
{
    format_group_error(group_error_buffer, "PNC!-%s", name);
    write_message_line(group_error_buffer);
    shut_down_graphics();
    terminate_program(1);
    return 0;
}
