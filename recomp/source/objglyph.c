#include "qapi.h"
#include "gstate.h"
#include "display.h"
/* Master-variant-marked object glyph refresh recovered from MAJIK.EXE. */

#define glyph_shared shared_game_state
extern unsigned char video_class;
/* video_class is the video-class byte at flat 0x522B1; the setup block
   starts 2417 bytes before it (0x51940). */
#define glyph_screen \
    (*(qmajik_display_runtime far *) \
      ((unsigned char far *)&video_class - QMAJIK_DISPLAY_SETUP_PREFIX_BYTES))
extern unsigned char floor_list_table;
/* &floor_list_table anchors the list-table region: +0 is the pointer to
   the floor-list table (0x40ACA), whose slots head each square's chain of
   lying records. */
#define glyph_object_groups \
    (*(qmajik_item far * far * far *)&floor_list_table)
extern unsigned char item_definition_data;
/* Per-class tables of 11-byte kind-glyph entries (pointer table at
   item_definition_data+16765, just past the terrain glyph entries at item_definition_data+16578). */
#define glyph_variant_groups \
    ((qmajik_item_kind far * far *) \
         (&item_definition_data + QMAJIK_ITEM_CLASS_POINTER_TABLE_OFFSET))
/* Entries 4, 5, 6 and 15 of the glyph-entry table at item_definition_data+16578: things
   whose glyph entry is one of these are never drawn by this pass. */
#define undrawn_glyph_entry_four \
    (*(qmajik_item_kind far *) \
         (&item_definition_data + QMAJIK_DOOR_KIND_FOUR_DATA_OFFSET))
#define undrawn_glyph_entry_five \
    (*(qmajik_item_kind far *) \
         (&item_definition_data + QMAJIK_DOOR_KIND_FIVE_DATA_OFFSET))
#define undrawn_glyph_entry_six \
    (*(qmajik_item_kind far *) \
         (&item_definition_data + QMAJIK_DOOR_KIND_SIX_DATA_OFFSET))
#define undrawn_glyph_entry_fifteen \
    (*(qmajik_item_kind far *) \
         (&item_definition_data + QMAJIK_UNDRAWN_KIND_FIFTEEN_DATA_OFFSET))
#ifndef __clang__
extern int position_is_in_view();
#endif
#ifndef __clang__
extern int blink_map_position();
#endif
#ifndef __clang__
extern int draw_game_text_at();
#endif

/* Draw the first lying record on the square that carries an effect whose
   kind word has the top bit set (a master-variant effect), skipping the
   four undrawn glyph entries.  Its kind glyph lands in the screen cell,
   blinks in place when on view (drawn in the ring colour), and the cell
   is marked changed. */
int refresh_object_glyph(int actor_context, int action_record_context,
                         int row_argument, int column_argument)
{
    qmajik_item far *object;
    qmajik_pool_record far *record;
    register int row;
    register int column;

    (void)actor_context;
    (void)action_record_context;
    column = column_argument;
    row = row_argument;
    object = glyph_object_groups[
        glyph_shared.grid[row][column].floor_list];
    while (object != 0) {
        if (glyph_variant_groups[object->item_class] + object->kind !=
                &undrawn_glyph_entry_four &&
            glyph_variant_groups[object->item_class] + object->kind !=
                &undrawn_glyph_entry_five &&
            glyph_variant_groups[object->item_class] + object->kind !=
                &undrawn_glyph_entry_six &&
            glyph_variant_groups[object->item_class] + object->kind !=
                &undrawn_glyph_entry_fifteen) {
            record = object->effects;
            while (record != 0) {
                if ((record->kind & QMAJIK_MASTER_VARIANT_MARK) != 0) {
                    glyph_shared.screen_cells[row][column].glyph =
                        glyph_variant_groups[object->item_class]
                            [object->kind].glyph;
                    glyph_shared.screen_cells[row][column].flags |=
                        QMAJIK_TERRAIN_CHANGED;
                    if (position_is_in_view(row, column) != 0) {
                        glyph_shared.glyph_echo.bytes[0] =
                            glyph_shared.screen_cells[row][column].glyph;
                        blink_map_position(glyph_shared.glyph_echo.word,
                                             row, column);
                        draw_game_text_at(
                            glyph_screen.effect_glyph_colour,
                            (row - glyph_shared.view_top + 1) *
                                glyph_screen.cell_width,
                            (column - glyph_shared.view_left + 1) *
                                glyph_screen.cell_height,
                            &glyph_shared.glyph_echo.bytes[0]);
                    }
                    else
                        glyph_shared.screen_cells[row][column].flags |=
                            QMAJIK_TERRAIN_CHANGED;
                    return 0;
                }
                record = record->next;
            }
        }
        object = object->next;
    }
    return 0;
}
