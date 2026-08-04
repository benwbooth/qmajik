#include "gstate.h"
/* Actor teleport and display repair recovered from MAJIK.EXE. */

struct teleport_actor {
    char unused_00[0x24];
    int progress;
    char unused_26[5];
    unsigned char row;
    unsigned char column;
    unsigned char unused_2d;
    unsigned char view_kind;
};

struct teleport_display_cell {
    unsigned char glyph;
    unsigned char flags;
};

typedef struct teleport_display_cell teleport_display_row[50];

struct teleport_shared_state {
    char unused_0000[0x60];
    unsigned char output_glyph;
    char unused_0061[0xb3];
    int view_row;
    int view_column;
    char unused_0118[0x1d];
    struct teleport_actor far *target_actor;
    char unused_0139[2];
    teleport_display_row far *display;
    char unused_013f[4];
    struct teleport_actor far *focus_actor;
};

struct teleport_screen_state {
    char unused_0000[0x98b];
    unsigned int row_scale;
    char unused_098d[0x0c];
    int draw_context;
    char unused_099b[8];
    unsigned int column_scale;
};

#define teleport_shared \
    (*(struct teleport_shared_state near *)QMAJIK_GAME_DATA_BASE)
extern unsigned char display_mode;
#define teleport_screen \
    (*(struct teleport_screen_state near *) \
         ((unsigned char near *)&display_mode - 2417U))
extern int play_sound_effect();
extern int detach_actor_from_cell();
extern void moveto(int x, int y);
extern int map_cell_glyph(int row, int column);
extern int draw_game_text();
extern int write_message_line();
extern int find_open_position();
extern int place_cell_payload();
extern int record_is_in_view(struct teleport_actor far *actor);
extern int adjust_scrolling_view();
extern int refresh_actor_view_edges();

static char teleport_message[] = "you teleport";

int teleport_actor(struct teleport_actor far *actor)
{
    int display_code;
    int far *row_address;
    int far *column_address;
    int selected_row;
    int selected_column;
    register int row;
    register int column;

    row = actor->row;
    column = actor->column;
    if (teleport_shared.target_actor->row - row < 2 ||
        teleport_shared.target_actor->column - column < 2)
        return 0;

    play_sound_effect(13);
    detach_actor_from_cell(actor);
    if (teleport_shared.focus_actor == actor) {
        moveto(
            (row - teleport_shared.view_row + 1) *
                teleport_screen.row_scale,
            (column - teleport_shared.view_column + 1) *
                teleport_screen.column_scale);
        display_code = map_cell_glyph(row, column);
        teleport_shared.output_glyph = display_code & 0xff;
        draw_game_text(0, &teleport_shared.output_glyph);
        write_message_line(teleport_message);
        teleport_shared.display[row][column].glyph =
            display_code & 0xff;
    }
    teleport_shared.display[row][column].flags |= 1;

    row_address = &selected_row;
    column_address = &selected_column;
    *row_address = teleport_shared.target_actor->row;
    *column_address = teleport_shared.target_actor->column;
    find_open_position(row_address, column_address);
    place_cell_payload(*row_address, *column_address, actor);

    if (teleport_shared.focus_actor == actor) {
        if (record_is_in_view(teleport_shared.focus_actor) == 0)
            adjust_scrolling_view(
                teleport_shared.focus_actor->row,
                teleport_shared.focus_actor->column,
                0, 4, teleport_shared.focus_actor->view_kind);
        refresh_actor_view_edges(actor);
    }
    return 1;
}
