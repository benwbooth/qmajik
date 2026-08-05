#include "qapi.h"
#include "gstate.h"
#include "display.h"
/* Bounded visible coordinate-line walk recovered from MAJIK.EXE. */

extern unsigned char video_class;
#define line_shared shared_game_state
#define line_screen                                                \
    (*(qmajik_display_runtime far *)                                \
         ((unsigned char far *)&video_class - QMAJIK_DISPLAY_SETUP_PREFIX_BYTES))
#ifndef __clang__
extern int __abs__(int operand);
#endif
#ifndef __clang__
extern int position_is_in_view(int row, int column);
#endif
#ifndef __clang__
extern int can_see_coordinate();
#endif
#ifndef __clang__
extern void moveto(int x, int y);
#endif
#ifndef __clang__
extern void draw_game_text();
#endif
#ifdef QMAJIK_EFFECT_TRANSLATION_UNIT
#define refresh_line_actor_edges refresh_actor_view_edges
#else
#ifndef __clang__
extern void refresh_line_actor_edges(qmajik_actor far *actor);
#endif
#endif

enum visible_line_rule {
    VISIBLE_LINE_STEP_COST = 10
};

/* Walk *row_pointer/*column_pointer along the line toward the target
   square, drawing the glyph on squares in the hero's view and sight;
   each square costs 10 of the budget.  Returns 0 when blocking terrain
   (kind 3 or 8) ends the walk, 1 otherwise; refreshes the hero's view
   edges when the hero is the acting creature. */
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

    /* Line-shape bits record which coordinate dominates the walk. */
    if (row_magnitude == column_magnitude)
        direction = QMAJIK_LINE_SHAPE_DIAGONAL;
    if (column_magnitude > row_magnitude)
        direction = QMAJIK_LINE_SHAPE_COLUMN_MAJOR;
    if (row_magnitude > column_magnitude)
        direction = QMAJIK_LINE_SHAPE_ROW_MAJOR;
    if (row_magnitude == 0)
        direction = QMAJIK_LINE_SHAPE_SINGLE_ROW;
    if (column_magnitude == 0)
        direction = QMAJIK_LINE_SHAPE_SINGLE_COLUMN;

    row_magnitude = delta_row;
    column_magnitude = delta_column;
    while (delta_row != 0 || delta_column != 0) {
        switch (direction) {
        case QMAJIK_LINE_SHAPE_DIAGONAL:
            *row_pointer += row_step;
        case QMAJIK_LINE_SHAPE_SINGLE_ROW:
            *column_pointer += column_step;
            break;
        case QMAJIK_LINE_SHAPE_SINGLE_COLUMN:
            *row_pointer += row_step;
            break;
        case QMAJIK_LINE_SHAPE_COLUMN_MAJOR:
            *column_pointer += column_step;
            *row_pointer =
                (line_constant - row_magnitude * *column_pointer) /
                (column_magnitude * -1);
            break;
        case QMAJIK_LINE_SHAPE_ROW_MAJOR:
            *row_pointer += row_step;
            *column_pointer =
                (column_magnitude * *row_pointer + line_constant) /
                row_magnitude;
            break;
        }

        if (position_is_in_view(*row_pointer, *column_pointer) != 0 &&
            can_see_coordinate(line_shared.hero,
                                    *row_pointer, *column_pointer) != 0 &&
            glyph != 0) {
            moveto(
                (*row_pointer - line_shared.view_top + 1) *
                    line_screen.cell_width,
                (*column_pointer - line_shared.view_left + 1) *
                    line_screen.cell_height);
            line_shared.glyph_echo.bytes[0] = glyph;
            line_shared.screen_cells[*row_pointer][*column_pointer].glyph =
                line_shared.glyph_echo.bytes[0];
            draw_game_text(line_screen.effect_glyph_colour,
                           &line_shared.glyph_echo.bytes[0]);
            line_shared.screen_cells[*row_pointer][*column_pointer].flags |=
                QMAJIK_DISPLAY_CELL_CHANGED;
        }

        if (ignore_blocking_terrain == 0) {
            terrain_kind =
                line_shared.grid[*row_pointer][*column_pointer].terrain;
            if (terrain_kind == QMAJIK_TERRAIN_WALLED ||
                terrain_kind == QMAJIK_TERRAIN_WALL)
                return 0;
        }

        if ((budget -= VISIBLE_LINE_STEP_COST) <= 0)
            break;
        delta_row = target_row - *row_pointer;
        delta_column = target_column - *column_pointer;
    }

    if (line_shared.focus_actor == line_shared.hero)
        refresh_line_actor_edges(line_shared.hero);
    return 1;
}
