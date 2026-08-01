/* Dungeon-level heading renderer recovered from MAJIK.EXE. */

struct shared_panel_record {
    char unused_0000[0x0e];
    int panel_column;
    char unused_0010[0x110];
    int dungeon_level;
};

struct display_constants_record {
    char unused_0000[0x0e];
    int panel_column;
    char unused_0010[0x97b];
    unsigned int cell_width;
    char unused_098d[0x10];
    int text_color;
    char unused_099f[0x0a];
    int cell_height;
};

extern struct shared_panel_record shared_panel;
extern struct display_constants_record display_constants;
extern char far message_buffer[];
extern void clear_panel_line(int column, int count);
extern void move_graphics_cursor(int x, int y);
extern void format_message(char far *destination, char far *format, ...);
extern void draw_message_text(int color, char far *message);

static char royal_city_text[] = "Royal City";
static char city_sewers_text[] = "City Sewers";
static char dungeon_level_format[] = "DunLev %d";

int draw_dungeon_level_heading(void)
{
    clear_panel_line(shared_panel.panel_column +
                         display_constants.panel_column,
                     1);
    move_graphics_cursor((shared_panel.panel_column +
                          display_constants.panel_column) *
                             display_constants.cell_width,
                         display_constants.cell_height / 2 + 5);
    if (shared_panel.dungeon_level == 1) {
        draw_message_text(display_constants.text_color, royal_city_text);
    } else if (shared_panel.dungeon_level == 2) {
        draw_message_text(display_constants.text_color, city_sewers_text);
    } else {
        format_message(message_buffer, dungeon_level_format,
                       shared_panel.dungeon_level);
        draw_message_text(display_constants.text_color, message_buffer);
    }
    return 0;
}
