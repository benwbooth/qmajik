#include "qapi.h"
#include "gstate.h"
/* Hazard-record neutralization and cell redraw recovered from MAJIK.EXE. */

enum hazard_display_rule {
    HAZARD_VIEW_BORDER = 1
};

extern unsigned char floor_list_table;
extern unsigned char item_definition_data;
extern unsigned char video_class;
#define hazard_cell_heads \
    (*(qmajik_item far * far * far *)&floor_list_table)
#define hazard_definitions \
    ((qmajik_item_kind far * far *)(&item_definition_data + \
                                    QMAJIK_ITEM_CLASS_POINTER_TABLE_OFFSET))
#define hazard_row_scale \
    (*(unsigned int far *)(&video_class + QMAJIK_DISPLAY_ROW_SCALE_OFFSET))
#define hazard_column_scale \
    (*(unsigned int far *)(&video_class + \
                           QMAJIK_DISPLAY_COLUMN_SCALE_OFFSET))

/* Disarm the hazard on the square: find the floor record whose kind
   glyph is '^' or that carries a kind-0x56 effect, retarget its
   kind-0x42 record's handler to 0x79, wipe its kind-0x55 concealment
   record, then redraw the square (immediately when in view, otherwise
   just marked changed).  The record far pointer in the first two words
   is unused. */
int clear_map_hazard(int record_offset, int record_segment,
                     register int row, register int column)
{
    qmajik_item far *record;
    qmajik_pool_record far *found;

    record = hazard_cell_heads[
        shared_game_state.grid[row][column].floor_list];
    while (record != 0) {
        if (hazard_definitions[record->item_class][record->kind].glyph == '^' ||
            find_record_by_kind(record->effects, QMAJIK_EFFECT_HAZARD) != 0) {
            if ((found = find_record_by_kind(
                     record->effects, QMAJIK_EFFECT_HAZARD_TRIGGER)) != 0)
                found->handler = QMAJIK_HAZARD_DISARMED_HANDLER;

            found = find_record_by_kind(
                record->effects, QMAJIK_EFFECT_CONCEALED_ITEM);
            if (found != 0) {
                found->kind = QMAJIK_EFFECT_NONE;
                found->tag = QMAJIK_TAG_NONE;
            }

            shared_game_state.screen_cells[row][column].glyph =
                map_cell_glyph(row, column) & QMAJIK_LOW_BYTE_MASK;
            if (position_is_in_view(row, column) != 0) {
                moveto(
                    (row - shared_game_state.view_top + HAZARD_VIEW_BORDER) *
                        hazard_row_scale,
                    (column - shared_game_state.view_left +
                     HAZARD_VIEW_BORDER) *
                        hazard_column_scale);
                shared_game_state.glyph_echo.bytes[0] =
                    shared_game_state.screen_cells[row][column].glyph;
                draw_game_text(0, shared_game_state.glyph_echo.bytes);
            }
            shared_game_state.screen_cells[row][column].flags |=
                QMAJIK_TERRAIN_CHANGED;
            return 0;
        }
        record = record->next;
    }
    return 1;
}


#undef hazard_column_scale
#undef hazard_row_scale
#undef hazard_definitions
#undef hazard_cell_heads
