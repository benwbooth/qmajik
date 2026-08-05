#include "qapi.h"
#include "gstate.h"
/* Hidden-hazard glyph reveal recovered from MAJIK.EXE. */

enum hazard_reveal_display_rule {
    HAZARD_REVEAL_VIEW_BORDER = 1
};

extern unsigned char floor_list_table;
extern unsigned char item_definition_data;
extern unsigned char video_class;
#define reveal_cell_heads \
    (*(qmajik_item far * far * far *)&floor_list_table)
#define reveal_definitions \
    ((qmajik_item_kind far * far *)(&item_definition_data + \
                                    QMAJIK_ITEM_CLASS_POINTER_TABLE_OFFSET))
#define reveal_row_scale \
    (*(unsigned int far *)(&video_class + QMAJIK_DISPLAY_ROW_SCALE_OFFSET))
#define reveal_column_scale \
    (*(unsigned int far *)(&video_class + \
                           QMAJIK_DISPLAY_COLUMN_SCALE_OFFSET))

/* Reveal a hidden hazard on the square: find the floor record with a
   kind-0x8085 effect but no kind-0x55 concealment, put its kind's
   ground glyph on the screen grid, and draw it when the square is in
   view (otherwise mark the cell changed).  The record far pointer in
   the first two words is unused. */
int reveal_hidden_hazard(int record_offset, int record_segment,
                         register int row, register int column)
{
    qmajik_item far *record;

    record = reveal_cell_heads[
        shared_game_state.grid[row][column].floor_list];
    while (record != 0) {
        if (find_record_by_kind(
                record->effects, QMAJIK_EFFECT_CONCEALED_ITEM) == 0 &&
            find_record_by_kind(
                record->effects, QMAJIK_HIDDEN_HAZARD_MARKER) != 0) {
            shared_game_state.screen_cells[row][column].glyph =
                reveal_definitions[record->item_class][record->kind].glyph;
            if (position_is_in_view(row, column) != 0) {
                moveto(
                    (row - shared_game_state.view_top +
                     HAZARD_REVEAL_VIEW_BORDER) *
                        reveal_row_scale,
                    (column - shared_game_state.view_left +
                     HAZARD_REVEAL_VIEW_BORDER) *
                        reveal_column_scale);
                shared_game_state.glyph_echo.bytes[0] =
                    shared_game_state.screen_cells[row][column].glyph;
                draw_game_text(0, shared_game_state.glyph_echo.bytes);
            } else {
                shared_game_state.screen_cells[row][column].flags |=
                    QMAJIK_TERRAIN_CHANGED;
            }
            return 0;
        }
        record = record->next;
    }
    return 1;
}


#undef reveal_column_scale
#undef reveal_row_scale
#undef reveal_definitions
#undef reveal_cell_heads
