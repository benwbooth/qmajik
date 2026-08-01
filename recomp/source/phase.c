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

extern struct phase_shared_state phase_shared;
extern struct phase_screen_state phase_screen;
extern void select_phase_mode(int mode);
extern void remove_phase_actor(struct phase_actor far *actor);
extern void move_phase_cursor(int x, int y);
extern int phase_display_code(int row, int column);
extern int phase_cell_is_visible(int row, int column);
extern void draw_phase_image(int x, int y, void far *image, int mode);
extern void draw_phase_glyph(int context, unsigned char far *glyph);
extern void display_phase_message(char far *message);
extern int absolute_value(int value);
extern int random_below(int upper);
extern int phase_position_is_valid(int row, int column);
extern int phase_position_is_empty(int row, int column);
extern void place_phase_actor(int row, int column,
                              struct phase_actor far *actor);
extern int phase_actor_is_remote(struct phase_actor far *actor);
extern void adjust_phase_view(int row, int column, int direction,
                              int margin, unsigned char kind);
extern void finish_phase(struct phase_actor far *actor);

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
    select_phase_mode(13);
    remove_phase_actor(actor);

    if (phase_shared.focus_actor == actor) {
        move_phase_cursor(
            (row - phase_shared.view_row + 1) * phase_screen.row_scale,
            (column - phase_shared.view_column + 1) *
                phase_screen.column_scale);
        display_code = phase_display_code(row, column);
        if (phase_cell_is_visible(row, column) != 0) {
            draw_phase_image(
                (row - phase_shared.view_row + 1) * phase_screen.row_scale,
                (column - phase_shared.view_column + 1) *
                    phase_screen.column_scale,
                phase_shared.cell_image, 0);
            phase_shared.output_glyph = (unsigned char)display_code;
            draw_phase_glyph(0, &phase_shared.output_glyph);
        }
        display_phase_message(phase_message);
        phase_shared.display[row][column].glyph =
            (unsigned char)display_code;
    }

    phase_shared.display[row][column].flags |= 1;
    selected_row = selected_column = -1;
    while (absolute_value(selected_row - row) > 10 ||
           absolute_value(selected_column - column) > 10 ||
           phase_position_is_valid(selected_row, selected_column) == 0 ||
           phase_position_is_empty(selected_row, selected_column) == 0) {
        selected_row = random_below(100);
        selected_column = random_below(50);
    }

    actor->flags &= 0xfb;
    place_phase_actor(selected_row, selected_column, actor);
    if (phase_shared.focus_actor == actor) {
        if (phase_actor_is_remote(phase_shared.focus_actor) == 0)
            adjust_phase_view(
                phase_shared.focus_actor->row,
                phase_shared.focus_actor->column,
                0, 4, phase_shared.focus_actor->view_kind);
        finish_phase(actor);
    }
    return 1;
}
