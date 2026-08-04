/* Direction-sensitive scrolling-view adjustment recovered from MAJIK.EXE. */

struct viewport_cell {
    char unused_00[2];
    unsigned int definition_group;
    char unused_04[4];
};

typedef struct viewport_cell viewport_row_cells[50];

struct viewport_definition {
    char unused_00[0x2b];
    unsigned char row;
    unsigned char column;
};

#ifdef QMAJIK_NATIVE_DATA_C041
#define viewport_column_span (*(int near *)QMAJIK_ND000_ADDRESS(12))
#define viewport_row_span (*(int near *)QMAJIK_ND000_ADDRESS(14))
#define viewport_cells (*(viewport_row_cells far * near *)QMAJIK_ND000_ADDRESS(264))
#define viewport_row (*(int near *)QMAJIK_ND000_ADDRESS(276))
#define viewport_column (*(int near *)QMAJIK_ND000_ADDRESS(278))
#define previous_viewport_row (*(int near *)QMAJIK_ND000_ADDRESS(297))
#define previous_viewport_column (*(int near *)QMAJIK_ND000_ADDRESS(299))
#else
int viewport_column_span;
int viewport_row_span;
viewport_row_cells far *viewport_cells;
int viewport_row;
int viewport_column;
int previous_viewport_row;
int previous_viewport_column;
#endif

extern struct viewport_definition far * far *actor_groups_anchor;
#ifdef QMAJIK_VIEW_TRANSLATION_UNIT
#define clamp_viewport_column clamp_panel_row
#define clamp_viewport_row clamp_panel_column
#else
extern int clamp_viewport_column(int column);
extern int clamp_viewport_row(int row);
#endif
int adjust_scrolling_view(int row, int column, register int direction,
                          register int margin, unsigned char style)
{
    int column_near_edge;
    int column_far_edge;
    int row_far_edge;
    int row_near_edge;
    struct viewport_definition far *definition;

    definition = actor_groups_anchor[
        viewport_cells[row][column].definition_group];
    if (record_is_in_view(definition) == 0) {
        viewport_row = definition->row - 12;
        viewport_column = definition->column - 8;
        viewport_column = clamp_viewport_column(viewport_column);
        viewport_row = clamp_viewport_row(viewport_row);
        goto redraw;
    }

    column_near_edge = viewport_column + margin;
    column_far_edge = viewport_column + viewport_column_span - margin;
    row_far_edge = viewport_row + viewport_row_span - margin;
    row_near_edge = viewport_row + margin;

    if (column >= column_far_edge &&
        (direction == 0x150 || direction == 0x14f ||
         direction == 0x151)) {
        viewport_column =
            viewport_column + viewport_column_span - margin * 3;
        viewport_column =
            50 - viewport_column_span / 2 < viewport_column
                ? 50 - viewport_column_span / 2
                : viewport_column;
        if (previous_viewport_column != viewport_column)
            goto redraw;
    }
    if (column <= column_near_edge &&
        (direction == 0x148 || direction == 0x147 ||
         direction == 0x149)) {
        viewport_column = margin * 3 +
                          (viewport_column - viewport_column_span);
        viewport_column = clamp_viewport_column(viewport_column);
        if (previous_viewport_column != viewport_column)
            goto redraw;
    }
    if (row >= row_far_edge &&
        (direction == 0x149 || direction == 0x14d ||
         direction == 0x151)) {
        viewport_row = viewport_row + viewport_row_span - margin * 3;
        viewport_row =
            100 - viewport_row_span / 2 < viewport_row
                ? 100 - viewport_row_span / 2
                : viewport_row;
        if (previous_viewport_row != viewport_row)
            goto redraw;
    }
    if (row <= row_near_edge &&
        (direction == 0x14b || direction == 0x147 ||
         direction == 0x14f)) {
        viewport_row = margin * 3 + (viewport_row - viewport_row_span);
        viewport_row = clamp_viewport_row(viewport_row);
        if (previous_viewport_row != viewport_row) {
redraw:
            redraw_map_viewport(viewport_row, viewport_column, 0);
            return 1;
        }
    }
    return 0;
}
