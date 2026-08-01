/* Three-cycle map-cell blink recovered from MAJIK.EXE. */

struct blink_actor;

struct blink_cell {
    unsigned char glyph;
    unsigned char flags;
};

struct blink_row {
    struct blink_cell cells[50];
};

struct blink_shared_state {
    char unused_0000[0x60];
    unsigned char display_character;
    char unused_0061[0xaf];
    long screen_extent;
    int viewport_row;
    int viewport_column;
    char unused_0118[0x23];
    struct blink_row far *map;
    char unused_013f[4];
    struct blink_actor far *current_actor;
};

struct blink_display_constants {
    char unused_0000[0x98b];
    unsigned int cell_width;
    char unused_098d[0x0c];
    int normal_draw_mode;
    char unused_099b[8];
    unsigned int cell_height;
};

extern struct blink_shared_state shared_blink_state;
extern struct blink_display_constants blink_display_constants;
extern int actor_sees_blink_position(struct blink_actor far *actor,
                                     int row, int column);
extern int blink_position_is_visible(int row, int column);
extern void set_blink_viewport(int left, int top, long extent, int clip);
extern void move_blink_cursor(int x, int y);
extern void draw_blink_character(int mode, char far *character);

int blink_map_position(unsigned char character, register int row,
                       register int column)
{
    int cycle;
    int delay;

    if (actor_sees_blink_position(shared_blink_state.current_actor,
                                  row, column) != 0 &&
        blink_position_is_visible(row, column) == 1) {
        for (cycle = 0; cycle < 3; ++cycle) {
            set_blink_viewport(
                (row - shared_blink_state.viewport_row + 1) *
                    blink_display_constants.cell_width,
                (column - shared_blink_state.viewport_column + 1) *
                    blink_display_constants.cell_height,
                shared_blink_state.screen_extent, 0);
            move_blink_cursor(
                (row - shared_blink_state.viewport_row + 1) *
                    blink_display_constants.cell_width,
                (column - shared_blink_state.viewport_column + 1) *
                    blink_display_constants.cell_height);
            shared_blink_state.display_character = character;
            draw_blink_character(blink_display_constants.normal_draw_mode,
                                 &shared_blink_state.display_character);
            for (delay = 1; delay <= 16000; ++delay) {
            }

            set_blink_viewport(
                (row - shared_blink_state.viewport_row + 1) *
                    blink_display_constants.cell_width,
                (column - shared_blink_state.viewport_column + 1) *
                    blink_display_constants.cell_height,
                shared_blink_state.screen_extent, 0);
            move_blink_cursor(
                (row - shared_blink_state.viewport_row + 1) *
                    blink_display_constants.cell_width,
                (column - shared_blink_state.viewport_column + 1) *
                    blink_display_constants.cell_height);
            if ((shared_blink_state.display_character =
                     shared_blink_state.map[row].cells[column].glyph) != ' ')
                draw_blink_character(0,
                                     &shared_blink_state.display_character);
            for (delay = 1; delay <= 16000; ++delay) {
            }
        }
    }
    return 0;
}
