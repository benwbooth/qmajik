#include "qapi.h"
#include "effects.h"
#include "gstate.h"
#include "display.h"
/* Grid-line effect tracing and callback dispatch recovered from MAJIK.EXE. */

#ifndef __clang__
extern int __abs__(int operand);
#endif

typedef int (far *trace_handler)();

#ifdef QMAJIK_TYPEDATA_EXTERNAL
#include "typeview.h"
#define trace_definitions ((qmajik_action_definition near *)QMAJIK_TYPE_BYTES)
#define trace_handlers \
    ((trace_handler near *)(QMAJIK_TYPE_BYTES + \
                            QMAJIK_TYPE_HANDLER_TABLE_OFFSET))
#else
qmajik_action_definition trace_definitions[1];
trace_handler trace_handlers[1];
#endif
extern qmajik_display_runtime far trace_graphics;
extern unsigned long far * far trace_object_table;
extern unsigned long far * far trace_actor_table;

extern unsigned char floor_list_table;
extern unsigned char video_class;
#define trace_shared shared_game_state
#define trace_graphics                                             \
    (*(qmajik_display_runtime far *)                                \
         ((unsigned char far *)&video_class - \
          QMAJIK_DISPLAY_SETUP_PREFIX_BYTES))
#define trace_object_table \
    (*(unsigned long far * near *)&floor_list_table)
#define trace_actor_table \
    (*(unsigned long far * near *)(&floor_list_table + 4U))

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

/* Trace the effect line from *row/*column toward the target square:
   at every square reached, draw the glyph when the square is in view
   and the hero's sight path reaches it, then run the definition's
   on-creature, on-lying, and always handlers.  Blocking terrain (kind
   3 or 8) ends the trace unless ignore_terrain is set; each square
   costs 10 of remaining_range.  Returns the last handler handler_result. */
int trace_grid_effect(qmajik_pool_record far *source,
                      int far *row, int far *column,
                      int target_row, int target_column,
                      int remaining_range, int glyph,
                      int ignore_terrain)
{
    int row_difference;
    int column_difference;
    int row_step;
    int column_step;
    int terrain;
    int handler_result;
    unsigned int definition;
    int intercept;
    int direction;
    unsigned long lying_record;
    unsigned long creature_record;
    register int row_magnitude;
    register int column_magnitude;

    definition = source->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK;
    row_difference = target_row - *row;
    column_difference = target_column - *column;
    row_magnitude = __abs__(row_difference);
    column_magnitude = __abs__(column_difference);
    row_step = row_difference > 0 ? 1 : -1;
    column_step = column_difference > 0 ? 1 : -1;
    handler_result = 0;
    intercept = (*row * column_difference * -1) +
                (*column * row_difference);

    /* Line shapes: 1 diagonal, 2 vertical, 4 horizontal,
       8 mostly-vertical, 0x10 mostly-horizontal. */
    if (row_magnitude == column_magnitude)
        direction = QMAJIK_LINE_DIAGONAL;
    if (column_magnitude > row_magnitude)
        direction = QMAJIK_LINE_COLUMN_MAJOR;
    if (row_magnitude > column_magnitude)
        direction = QMAJIK_LINE_ROW_MAJOR;
    if (row_magnitude == 0)
        direction = QMAJIK_LINE_VERTICAL;
    if (column_magnitude == 0)
        direction = QMAJIK_LINE_HORIZONTAL;

    row_magnitude = row_difference;
    column_magnitude = column_difference;
    while (row_difference != 0 || column_difference != 0) {
        switch (direction) {
        case QMAJIK_LINE_DIAGONAL:
            *row += row_step;
        case QMAJIK_LINE_VERTICAL:
            *column += column_step;
            break;
        case QMAJIK_LINE_HORIZONTAL:
            *row += row_step;
            break;
        case QMAJIK_LINE_COLUMN_MAJOR:
            *column += column_step;
            *row = (intercept - (*column * row_magnitude)) /
                   (column_magnitude * -1);
            break;
        case QMAJIK_LINE_ROW_MAJOR:
            *row += row_step;
            *column = ((*row * column_magnitude) + intercept) / row_magnitude;
            break;
        }

        if (position_is_in_view(*row, *column) == 0)
            goto trace_callbacks;
        if (can_see_coordinate(trace_shared.hero,
                                    *row, *column) == 0)
            goto trace_callbacks;

        if (glyph != 0) {
            moveto(
                (*row - trace_shared.view_top + 1) *
                    trace_graphics.cell_width,
                (*column - trace_shared.view_left + 1) *
                    trace_graphics.cell_height);
            trace_shared.glyph_echo.bytes[0] = (char)glyph;
            draw_game_text(trace_graphics.effect_glyph_colour,
                           &trace_shared.glyph_echo.bytes[0]);
            trace_shared.screen_cells[*row][*column].glyph = (char)glyph;
            trace_shared.screen_cells[*row][*column].flags |=
                QMAJIK_TERRAIN_CHANGED;
        }

trace_callbacks:
        if (trace_definitions[definition].on_creature_handler != 0) {
            if ((creature_record = trace_actor_table[
                     trace_shared.grid[*row][*column].creature]) != 0)
                handler_result = trace_handlers[
                    trace_definitions[definition].on_creature_handler](
                        creature_record, source);
        }

        if (trace_definitions[definition].on_lying_handler != 0) {
            if ((lying_record = trace_object_table[
                     trace_shared.grid[*row][*column].floor_list]) != 0)
                handler_result = trace_handlers[
                    trace_definitions[definition].on_lying_handler](
                        lying_record, source);
        }

        if (trace_definitions[definition].always_handler != 0)
            handler_result = trace_handlers[
                trace_definitions[definition].always_handler](source,
                                                              *row,
                                                              *column);

        if (ignore_terrain == 0) {
            terrain = trace_shared.grid[*row][*column].terrain;
            if (terrain == QMAJIK_TERRAIN_WALLED ||
                terrain == QMAJIK_TERRAIN_WALL)
                break;
        }

        if ((remaining_range -= QMAJIK_TRACE_RANGE_COST_PER_SQUARE) <= 0)
            break;
        row_difference = target_row - *row;
        column_difference = target_column - *column;
    }
    return handler_result;
}
