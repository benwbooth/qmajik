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

extern struct teleport_shared_state teleport_shared;
extern struct teleport_screen_state teleport_screen;
extern void select_teleport_mode(int mode);
extern void remove_teleport_actor(struct teleport_actor far *actor);
extern void move_teleport_cursor(int x, int y);
extern int teleport_display_code(int row, int column);
extern void draw_teleport_glyph(int context, unsigned char far *glyph);
extern void display_teleport_message(char far *message);
extern void adjust_teleport_position(int far *row, int far *column);
extern void place_teleport_actor(int row, int column,
                                 struct teleport_actor far *actor);
extern int teleport_actor_is_remote(struct teleport_actor far *actor);
extern int adjust_teleport_view(int row, int column, int direction,
                                int margin, int kind);
extern void finish_teleport(struct teleport_actor far *actor);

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

    select_teleport_mode(13);
    remove_teleport_actor(actor);
    if (teleport_shared.focus_actor == actor) {
        move_teleport_cursor(
            (row - teleport_shared.view_row + 1) *
                teleport_screen.row_scale,
            (column - teleport_shared.view_column + 1) *
                teleport_screen.column_scale);
        display_code = teleport_display_code(row, column);
        teleport_shared.output_glyph = display_code & 0xff;
        draw_teleport_glyph(0, &teleport_shared.output_glyph);
        display_teleport_message(teleport_message);
        teleport_shared.display[row][column].glyph =
            display_code & 0xff;
    }
    teleport_shared.display[row][column].flags |= 1;

    row_address = &selected_row;
    column_address = &selected_column;
    *row_address = teleport_shared.target_actor->row;
    *column_address = teleport_shared.target_actor->column;
    adjust_teleport_position(row_address, column_address);
    place_teleport_actor(*row_address, *column_address, actor);

    if (teleport_shared.focus_actor == actor) {
        if (teleport_actor_is_remote(teleport_shared.focus_actor) == 0)
            adjust_teleport_view(
                teleport_shared.focus_actor->row,
                teleport_shared.focus_actor->column,
                0, 4, teleport_shared.focus_actor->view_kind);
        finish_teleport(actor);
    }
    return 1;
}
