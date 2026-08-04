#include "gstate.h"
/* Bounded visible coordinate-line walk recovered from MAJIK.EXE. */

struct line_map_cell {
    char unused_00[6];
    int terrain_kind;
};

typedef struct line_map_cell line_map_row[50];

struct line_display_cell {
    unsigned char glyph;
    unsigned char flags;
};

typedef struct line_display_cell line_display_row[50];

struct line_actor {
    int unused;
};

struct line_shared_state {
    char unused_0000[0x60];
    unsigned char output_glyph;
    char unused_0061[0xa7];
    line_map_row far *map;
    char unused_010c[8];
    int view_row;
    int view_column;
    char unused_0118[0x1d];
    struct line_actor far *active_actor;
    char unused_0139[2];
    line_display_row far *display;
    char unused_013f[4];
    struct line_actor far *focus_actor;
};

struct line_screen_state {
    char unused_0000[0x98b];
    unsigned int row_scale;
    char unused_098d[0x0c];
    int draw_context;
    char unused_099b[8];
    unsigned int column_scale;
};

extern unsigned char display_mode;
#define line_shared \
    (*(struct line_shared_state far *)QMAJIK_GAME_DATA_BASE)
#define line_screen                                                \
    (*(struct line_screen_state far *)                              \
         ((unsigned char far *)&display_mode - 2417U))
extern int __abs__(int value);
extern int position_is_in_view(int row, int column);
extern int path_reaches_coordinate();
extern void moveto(int x, int y);
extern void draw_game_text();
#ifdef QMAJIK_EFFECT_TRANSLATION_UNIT
#define refresh_line_actor_edges refresh_actor_view_edges
#else
extern void refresh_line_actor_edges(struct line_actor far *actor);
#endif

int walk_visible_coordinate_line(int far *row_pointer,
                                 int far *column_pointer,
                                 int target_row, int target_column,
                                 int budget, int glyph,
                                 int ignore_blocking_terrain)
{
    int delta_row;
    int delta_column;
    int row_step;
    int column_step;
    int line_constant;
    int direction;
    int terrain_kind;
    register int row_magnitude;
    register int column_magnitude;

    delta_row = target_row - *row_pointer;
    delta_column = target_column - *column_pointer;
    row_magnitude = __abs__(delta_row);
    column_magnitude = __abs__(delta_column);
    row_step = delta_row > 0 ? 1 : -1;
    column_step = delta_column > 0 ? 1 : -1;
    line_constant = *row_pointer * delta_column * -1 +
                    *column_pointer * delta_row;

    if (row_magnitude == column_magnitude)
        direction = 1;
    if (column_magnitude > row_magnitude)
        direction = 8;
    if (row_magnitude > column_magnitude)
        direction = 0x10;
    if (row_magnitude == 0)
        direction = 2;
    if (column_magnitude == 0)
        direction = 4;

    row_magnitude = delta_row;
    column_magnitude = delta_column;
    while (delta_row != 0 || delta_column != 0) {
        switch (direction) {
        case 1:
            *row_pointer += row_step;
        case 2:
            *column_pointer += column_step;
            break;
        case 4:
            *row_pointer += row_step;
            break;
        case 8:
            *column_pointer += column_step;
            *row_pointer =
                (line_constant - row_magnitude * *column_pointer) /
                (column_magnitude * -1);
            break;
        case 0x10:
            *row_pointer += row_step;
            *column_pointer =
                (column_magnitude * *row_pointer + line_constant) /
                row_magnitude;
            break;
        }

        if (position_is_in_view(*row_pointer, *column_pointer) != 0 &&
            path_reaches_coordinate(line_shared.focus_actor,
                                    *row_pointer, *column_pointer) != 0 &&
            glyph != 0) {
            moveto(
                (*row_pointer - line_shared.view_row + 1) *
                    line_screen.row_scale,
                (*column_pointer - line_shared.view_column + 1) *
                    line_screen.column_scale);
            line_shared.output_glyph = glyph;
            line_shared.display[*row_pointer][*column_pointer].glyph =
                line_shared.output_glyph;
            draw_game_text(line_screen.draw_context,
                           &line_shared.output_glyph);
            line_shared.display[*row_pointer][*column_pointer].flags |= 1;
        }

        if (ignore_blocking_terrain == 0) {
            terrain_kind =
                line_shared.map[*row_pointer][*column_pointer].terrain_kind;
            if (terrain_kind == 3 || terrain_kind == 8)
                return 0;
        }

        if ((budget -= 10) <= 0)
            break;
        delta_row = target_row - *row_pointer;
        delta_column = target_column - *column_pointer;
    }

    if (line_shared.active_actor == line_shared.focus_actor)
        refresh_line_actor_edges(line_shared.focus_actor);
    return 1;
}
