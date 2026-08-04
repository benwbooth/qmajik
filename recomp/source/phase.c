#include "gstate.h"
/* Random actor phase-away relocation recovered from MAJIK.EXE. */

struct phase_actor {
    char unused_00[0x2b];
    unsigned char row;
    unsigned char column;
    char unused_2d;
    unsigned char view_kind;
    char unused_2f;
    unsigned char flags;
};

struct phase_display_cell {
    unsigned char glyph;
    unsigned char flags;
};

typedef struct phase_display_cell phase_display_row[50];

struct phase_shared_state {
    char unused_0000[0x60];
    unsigned char output_glyph;
    char unused_0061[0xaf];
    void far *cell_image;
    int view_row;
    int view_column;
    char unused_0118[0x23];
    phase_display_row far *display;
    char unused_013f[4];
    struct phase_actor far *focus_actor;
};

struct phase_screen_state {
    char unused_0000[0x98b];
    unsigned int row_scale;
    char unused_098d[0x16];
    unsigned int column_scale;
};

#define phase_shared (*(struct phase_shared_state far *)QMAJIK_GAME_DATA_BASE)
#define phase_screen                                                \
    (*(struct phase_screen_state far *)                              \
         ((unsigned char far *)&display_mode - 2417U))
extern int random_below(int upper);

static char phase_message[] = "you phase away";

int phase_actor_away(struct phase_actor far *actor)
{
    int selected_row;
    int selected_column;
    int display_code;
    register int row;
    register int column;

    row = actor->row;
    column = actor->column;
    play_sound_effect(13);
    detach_actor_from_cell(actor);

    if (phase_shared.focus_actor == actor) {
        moveto(
            (row - phase_shared.view_row + 1) * phase_screen.row_scale,
            (column - phase_shared.view_column + 1) *
                phase_screen.column_scale);
        display_code = map_cell_glyph(row, column);
        if (position_is_in_view(row, column) != 0) {
            putimage(
                (row - phase_shared.view_row + 1) * phase_screen.row_scale,
                (column - phase_shared.view_column + 1) *
                    phase_screen.column_scale,
                phase_shared.cell_image, 0);
            phase_shared.output_glyph = (unsigned char)display_code;
            draw_game_text(0, &phase_shared.output_glyph);
        }
        write_message_line(phase_message);
        phase_shared.display[row][column].glyph =
            (unsigned char)display_code;
    }

    phase_shared.display[row][column].flags |= 1;
    selected_row = selected_column = -1;
    while (abs(selected_row - row) > 10 ||
           abs(selected_column - column) > 10 ||
           position_in_bounds(selected_row, selected_column) == 0 ||
           cell_accepts_object(selected_row, selected_column) == 0) {
        selected_row = random_below(100);
        selected_column = random_below(50);
    }

    actor->flags &= 0xfb;
    place_cell_payload(selected_row, selected_column, actor);
    if (phase_shared.focus_actor == actor) {
        if (record_is_in_view(phase_shared.focus_actor) == 0)
            adjust_scrolling_view(
                phase_shared.focus_actor->row,
                phase_shared.focus_actor->column,
                0, 4, phase_shared.focus_actor->view_kind);
        refresh_actor_view_edges(actor);
    }
    return 1;
}
