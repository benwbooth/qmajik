#include "gstate.h"
/* Grid-line effect tracing and callback dispatch recovered from MAJIK.EXE. */

extern int __abs__(int value);

struct trace_source {
    char unused_00[8];
    unsigned int definition;
};

struct trace_entity {
    char unused_00[4];
};

struct trace_definition {
    char unused_00[0x0f];
    int object_handler;
    int actor_handler;
    int direct_handler;
    char unused_15[0x0c];
};

struct trace_map_cell {
    unsigned int object_index;
    unsigned int actor_index;
    char unused_04[2];
    int terrain;
};

struct trace_display_cell {
    unsigned char glyph;
    unsigned char flags;
};

typedef struct trace_map_cell trace_map_row[50];
typedef struct trace_display_cell trace_display_row[50];
typedef int (far *trace_handler)();

struct trace_actor {
    char unused_00[0x2b];
    unsigned char row;
    unsigned char column;
};

struct trace_shared_state {
    char unused_0000[0x60];
    unsigned char draw_character;
    char unused_0061[0xa7];
    trace_map_row far *map;
    char unused_010c[8];
    int view_row;
    int view_column;
    char unused_0118[0x23];
    trace_display_row far *display_map;
    char unused_013f[4];
    struct trace_actor far *player_actor;
};

struct trace_graphics_state {
    char unused_0000[0x98b];
    int cell_width;
    char unused_098d[0x0c];
    int text_window;
    char unused_099b[8];
    int cell_height;
};

#ifdef QMAJIK_TYPEDATA_EXTERNAL
#include "typeview.h"
#define trace_definitions ((struct trace_definition near *)QMAJIK_TYPE_BYTES)
#define trace_handlers ((trace_handler near *)(QMAJIK_TYPE_BYTES + 5841))
#else
struct trace_definition trace_definitions[1];
trace_handler trace_handlers[1];
#endif
extern struct trace_shared_state far trace_shared;
extern struct trace_graphics_state far trace_graphics;
extern unsigned long far * far trace_object_table;
extern unsigned long far * far trace_actor_table;

extern unsigned char actor_detach_error;
extern unsigned char display_mode;
#define trace_shared \
    (*(struct trace_shared_state far *)QMAJIK_GAME_DATA_BASE)
#define trace_graphics                                             \
    (*(struct trace_graphics_state far *)                           \
         ((unsigned char far *)&display_mode - 2417U))
#define trace_object_table \
    (*(unsigned long far * near *)&actor_detach_error)
#define trace_actor_table \
    (*(unsigned long far * near *)(&actor_detach_error + 4U))

extern int position_is_in_view(int row, int column);
extern int path_reaches_coordinate();
extern void moveto(int x, int y);
extern void draw_game_text();

int trace_grid_effect(struct trace_source far *source,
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
    int result;
    unsigned int definition;
    int intercept;
    int direction;
    unsigned long object;
    unsigned long actor;
    register int horizontal;
    register int vertical;

    definition = source->definition & 0x7fff;
    row_difference = target_row - *row;
    column_difference = target_column - *column;
    horizontal = __abs__(row_difference);
    vertical = __abs__(column_difference);
    row_step = row_difference > 0 ? 1 : -1;
    column_step = column_difference > 0 ? 1 : -1;
    result = 0;
    intercept = (*row * column_difference * -1) +
                (*column * row_difference);

    if (horizontal == vertical)
        direction = 1;
    if (vertical > horizontal)
        direction = 8;
    if (horizontal > vertical)
        direction = 0x10;
    if (horizontal == 0)
        direction = 2;
    if (vertical == 0)
        direction = 4;

    horizontal = row_difference;
    vertical = column_difference;
    while (row_difference != 0 || column_difference != 0) {
        switch (direction) {
        case 1:
            *row += row_step;
        case 2:
            *column += column_step;
            break;
        case 4:
            *row += row_step;
            break;
        case 8:
            *column += column_step;
            *row = (intercept - (*column * horizontal)) /
                   (vertical * -1);
            break;
        case 0x10:
            *row += row_step;
            *column = ((*row * vertical) + intercept) / horizontal;
            break;
        }

        if (position_is_in_view(*row, *column) == 0)
            goto trace_callbacks;
        if (path_reaches_coordinate(trace_shared.player_actor,
                                    *row, *column) == 0)
            goto trace_callbacks;

        if (glyph != 0) {
            moveto(
                (*row - trace_shared.view_row + 1) *
                    trace_graphics.cell_width,
                (*column - trace_shared.view_column + 1) *
                    trace_graphics.cell_height);
            trace_shared.draw_character = (char)glyph;
            draw_game_text(trace_graphics.text_window,
                           &trace_shared.draw_character);
            trace_shared.display_map[*row][*column].glyph = (char)glyph;
            trace_shared.display_map[*row][*column].flags |= 1;
        }

trace_callbacks:
        if (trace_definitions[definition].actor_handler != 0) {
            if ((actor = trace_actor_table[
                     trace_shared.map[*row][*column].actor_index]) != 0)
                result = trace_handlers[
                    trace_definitions[definition].actor_handler](actor,
                                                                 source);
        }

        if (trace_definitions[definition].object_handler != 0) {
            if ((object = trace_object_table[
                     trace_shared.map[*row][*column].object_index]) != 0)
                result = trace_handlers[
                    trace_definitions[definition].object_handler](object,
                                                                  source);
        }

        if (trace_definitions[definition].direct_handler != 0)
            result = trace_handlers[
                trace_definitions[definition].direct_handler](source,
                                                               *row,
                                                               *column);

        if (ignore_terrain == 0) {
            terrain = trace_shared.map[*row][*column].terrain;
            if (terrain == 3 || terrain == 8)
                break;
        }

        if ((remaining_range -= 10) <= 0)
            break;
        row_difference = target_row - *row;
        column_difference = target_column - *column;
    }
    return result;
}
