#include "gstate.h"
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

extern int display_mode;
#define display_constants \
    (*(struct display_constants_record far *) \
          ((unsigned char far *)&display_mode - 2417U))
#define game_display_state \
    (*(struct game_display_state_record far *)QMAJIK_GAME_DATA_BASE)
#define message_panel_limit \
    (*(int far *)((unsigned char far *)&display_mode - 2405U))

extern void putimage(int left, int top, void far *pattern, int border);
extern void getimage(int left, int top, int right, int bottom,
                         void far *pattern);
extern void moveto(int x, int y);
extern void draw_game_text(int color, char far *text);
extern int read_key_code(void);
extern int strlen(char far *text);
extern char far *strcpy(char far *destination, char far *source);
extern void play_sound_effect(int mode);
extern int rand(void);
extern char far shared_message_buffer[];
#define group_error_buffer shared_message_buffer
extern void sprintf(char far *destination, char far *format,
                               char far *name);
extern void getch(void);
extern void exit(int status);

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

#ifdef QMAJIK_NATIVE_DATA_MAP
#define fatal_text_one ((char near *)&nd001 + 76)
#define fatal_text_two ((char near *)&nd001 + 99)
#define fatal_text_three ((char near *)&nd001 + 119)
#define cell_group_error_text ((char near *)&nd001 + 136)
#define cell_object_group_error_text ((char near *)&nd001 + 141)
#define misc_group_error_text ((char near *)&nd001 + 146)
#define msgutil_state (*(struct msgutil_state_record near *)&nd001)
#else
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
#endif

int clear_message_area(void)
{
    register int row;
    register int column;

    for (row = 0; row < 5; ++row) {
        for (column = 0; column < display_constants.columns; ++column) {
            putimage(display_constants.origin_x * column +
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
            moveto(
                display_constants.origin_x,
                (game_display_state.panel_row + 1) *
                        display_constants.row_height +
                    (display_constants.cell_height / 2 + 5) * 4);
            draw_game_text(display_constants.text_color,
                              "<spacebar for more>");
        } while (read_key_code() != 0x20);
        clear_message_area();
    } else {
        --game_display_state.message_line;
        getimage(0,
                     display_constants.cell_height / 2 +
                         (game_display_state.panel_row + 1) *
                             display_constants.row_height + 5,
                     display_constants.cell_width *
                         display_constants.panel_width_multiplier,
                     (game_display_state.panel_row + 1) *
                             display_constants.row_height +
                         (display_constants.cell_height / 2 + 5) * 5 - 2,
                     game_display_state.background_pattern);
        putimage(0,
                   (game_display_state.panel_row + 1) *
                       display_constants.row_height,
                   game_display_state.background_pattern, 0);
        length = msgutil_state.last_message_length;
        if (display_constants.double_text_width == 2)
            length = length << 1;
        for (column = 0; column < length + 3; ++column) {
            putimage(display_constants.origin_x * column +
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
        putimage(display_constants.cell_width * column +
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
    if (strlen(text) >= message_panel_limit) {
        for (index = message_panel_limit; index > 0; --index) {
            if (text[index] == ' ') {
                continuation[0] = '\0';
                strcpy(continuation, text + index);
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
    moveto(
        display_constants.origin_x,
        (game_display_state.panel_row + 1) * display_constants.row_height +
            (display_constants.cell_height / 2 + 5) *
                game_display_state.message_line);
    draw_game_text(display_constants.text_color, text);
    ++game_display_state.message_line;
    msgutil_state.last_message_length = strlen(text);
    if (msgutil_state.last_message_length >= message_panel_limit)
        msgutil_state.last_message_length = message_panel_limit - 1;
    if (continuation[0] == '\0')
        return 0;
    if (display_constants.mode_flag != 0) {
        if (game_display_state.message_line == 4)
            scroll_message_area();
    } else if (game_display_state.message_line == 5) {
        scroll_message_area();
    }
    moveto(
        display_constants.origin_x,
        (game_display_state.panel_row + 1) * display_constants.row_height +
            (display_constants.cell_height / 2 + 5) *
                game_display_state.message_line);
    draw_game_text(display_constants.text_color, continuation);
    ++game_display_state.message_line;
    msgutil_state.last_message_length = strlen(continuation);
    return 0;
}

int show_fatal_message_one(void)
{
    play_sound_effect(5);
    write_message_line(msgutil_state.fatal_message_one);
    return 0;
}

int show_fatal_message_two(void)
{
    play_sound_effect(5);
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
    play_sound_effect(1);
    write_message_line("it's cursed and can't be removed");
    return 1;
}

int random_below(int upper)
{
    long value;

    if (upper == 0)
        return 1;
    value = rand();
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
    sprintf(group_error_buffer, "PNC!-%s", name);
    write_message_line(group_error_buffer);
    getch();
    exit(1);
    return 0;
}
