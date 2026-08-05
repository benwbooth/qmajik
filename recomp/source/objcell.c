#include "qapi.h"
#include "gstate.h"
#include "display.h"
/* Topmost lying-object glyph selection and redraw recovered from MAJIK.EXE. */

enum object_cell_rule {
    OBJECT_REVEAL_LEVEL_MULTIPLIER = 5,
    OBJECT_DRAW_STYLE = 0,
    OBJECT_VIEW_COORDINATE_BIAS = 1
};

#define object_cell_shared shared_game_state
extern unsigned char floor_list_table;
/* &floor_list_table anchors the list-table region: +0 is the pointer to
   the floor-list table (0x40ACA), whose slots head each square's chain of
   lying records. */
#define object_cell_heads \
    (*(qmajik_item far * far * far *)&floor_list_table)
extern unsigned char item_definition_data;
/* Per-class tables of 11-byte kind-glyph entries (pointer table at
   item_definition_data+16765, just past the terrain glyph entries at item_definition_data+16578). */
#define object_cell_definitions \
    ((qmajik_item_kind far * far *) \
         (&item_definition_data + QMAJIK_ITEM_CLASS_POINTER_TABLE_OFFSET))
/* Entries 4, 5, 9 and 6 of the glyph-entry table at item_definition_data+16578: things
   whose glyph entry is one of these are never drawn by this pass. */
#define undrawn_cell_entry_four \
    (*(qmajik_item_kind far *) \
         (&item_definition_data + QMAJIK_DOOR_KIND_FOUR_DATA_OFFSET))
#define undrawn_cell_entry_five \
    (*(qmajik_item_kind far *) \
         (&item_definition_data + QMAJIK_DOOR_KIND_FIVE_DATA_OFFSET))
#define undrawn_cell_entry_nine \
    (*(qmajik_item_kind far *) \
         (&item_definition_data + QMAJIK_UNDRAWN_KIND_NINE_DATA_OFFSET))
#define undrawn_cell_entry_six \
    (*(qmajik_item_kind far *) \
         (&item_definition_data + QMAJIK_DOOR_KIND_SIX_DATA_OFFSET))
#ifndef __clang__
extern void far * find_record_by_kind();
#endif
#ifndef __clang__
extern int random_below();
#endif
#ifndef __clang__
extern int detach_and_free_object_run();
#endif
#ifndef __clang__
extern int position_is_in_view();
#endif
#ifndef __clang__
extern int blink_map_position();
#endif
#ifndef __clang__
extern int draw_game_text_at();
#endif
extern unsigned char video_class;
#define object_cell_screen \
    (*(qmajik_display_runtime far *) \
         ((unsigned char far *)&video_class - \
          QMAJIK_DISPLAY_SETUP_PREFIX_BYTES))

/* Pick the square's topmost drawable lying record and draw its glyph.
   Skipped: records in a pile (flags & 0x10), records carrying a kind-0x56
   child, and the four undrawn glyph entries.  A record concealed by a
   kind-0x55 child (catalog: the concealment kind) needs a reveal roll
   against five times the perceiver's level; revealed, the concealment is
   detached and freed.  The chosen glyph lands in the screen cell, blinks
   in place when on view, and the cell is marked changed. */
int refresh_object_cell(qmajik_pool_record far *actor,
                        register int row, register int column)
{
    qmajik_item far *object;
    qmajik_pool_record far *record;
    int actor_level;

    actor_level = actor->magnitude;
    object = object_cell_heads[
        object_cell_shared.grid[row][column].floor_list];
    while (object != 0) {
        if ((object->flags & QMAJIK_ITEM_IN_PILE) == 0 &&
            find_record_by_kind(object->effects, QMAJIK_EFFECT_HAZARD) == 0) {
            if (&object_cell_definitions[object->item_class][object->kind] ==
                &undrawn_cell_entry_four)
                return 0;
            if (&object_cell_definitions[object->item_class][object->kind] ==
                &undrawn_cell_entry_five)
                return 0;
            if (&object_cell_definitions[object->item_class][object->kind] ==
                &undrawn_cell_entry_nine)
                return 0;
            if (&object_cell_definitions[object->item_class][object->kind] ==
                &undrawn_cell_entry_six)
                return 0;

            /* A sufficiently strong reveal roll strips concealment. */
            if ((record = find_record_by_kind(
                     object->effects, QMAJIK_EFFECT_CONCEALED_ITEM)) !=
                0) {
                if (random_below(QMAJIK_PERCENT_ROLL_FACES) >=
                    actor_level * OBJECT_REVEAL_LEVEL_MULTIPLIER)
                    return 0;
                detach_and_free_object_run(object, record);
            }

            object_cell_shared.screen_cells[row][column].glyph =
                object_cell_definitions[object->item_class][object->kind].glyph;
            object_cell_shared.screen_cells[row][column].flags |=
                QMAJIK_TERRAIN_CHANGED;
            if (position_is_in_view(row, column) != 0) {
                object_cell_shared.glyph_echo.bytes[0] =
                    object_cell_shared.screen_cells[row][column].glyph;
                blink_map_position(object_cell_shared.glyph_echo.word,
                                         row, column);
                draw_game_text_at(
                    OBJECT_DRAW_STYLE,
                    (row - object_cell_shared.view_top +
                     OBJECT_VIEW_COORDINATE_BIAS) *
                        object_cell_screen.cell_width,
                    (column - object_cell_shared.view_left +
                     OBJECT_VIEW_COORDINATE_BIAS) *
                        object_cell_screen.cell_height,
                    &object_cell_shared.glyph_echo.bytes[0]);
            } else {
                object_cell_shared.screen_cells[row][column].flags |=
                    QMAJIK_TERRAIN_CHANGED;
            }
            return 0;
        }

        /* Skip one full fastened run, then advance to the next pile item. */
        while ((object->flags & QMAJIK_ITEM_CHAINED) != 0) {
            object = object->next;
        }
        if (object != 0)
            object = object->next;
    }
    return 0;
}
