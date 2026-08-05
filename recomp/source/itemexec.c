#include "qapi.h"
#include "effects.h"
#include "gstate.h"
#include "display.h"
/* Item-definition callback execution recovered from MAJIK.EXE. */

typedef int (far *item_handler)();

#ifdef QMAJIK_TYPEDATA_EXTERNAL
#include "typeview.h"
#define item_definitions ((qmajik_action_definition near *)QMAJIK_TYPE_BYTES)
#define item_handlers ((item_handler near *)(QMAJIK_TYPE_BYTES + 5841))
#else
qmajik_action_definition item_definitions[177];
item_handler item_handlers[1];
#endif

extern unsigned char floor_list_table;
extern unsigned char video_class;
#define item_shared shared_game_state
#define item_screen                                                \
    (*(qmajik_display_runtime far *)                                \
         ((unsigned char far *)&video_class - QMAJIK_DISPLAY_SETUP_PREFIX_BYTES))
#define item_cell_groups \
    (*(void far * far * near *)&floor_list_table)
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

/* Run an item's handlers at the actor's own square: draw the
   definition's glyph when the square is in the hero's view and sight,
   then run the on-creature handler on the actor itself, the on-lying
   handler on the square's floor chain, and the always handler.  An
   actor no longer there (state bit 0x80) is skipped. */
int execute_item_callbacks(qmajik_actor far *actor,
                           qmajik_pool_record far *item)
{
    unsigned char glyph;
    void far *lying_record;
    int handler_result;
    unsigned int definition;
    register int row;
    register int column;

    if ((actor->state_flags & QMAJIK_CREATURE_GONE) != 0)
        return 0;

    row = actor->row;
    column = actor->column;
    glyph = item_definitions[item->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK].glyph;
    definition = item->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK;
    handler_result = 0;

    if (glyph != 0 &&
        position_is_in_view(row, column) != 0 &&
        can_see_coordinate(item_shared.hero, row, column) != 0) {
        moveto(
            (row - item_shared.view_top + 1) * item_screen.cell_width,
            (column - item_shared.view_left + 1) *
                item_screen.cell_height);
        item_shared.glyph_echo.bytes[0] = glyph;
        draw_game_text(item_screen.effect_glyph_colour,
                       &item_shared.glyph_echo.bytes[0]);
        item_shared.screen_cells[row][column].glyph =
            item_shared.glyph_echo.bytes[0];
        item_shared.screen_cells[row][column].flags |= 1;
    }

    if (item_definitions[definition].on_creature_handler != 0)
        handler_result = item_handlers[
            item_definitions[definition].on_creature_handler](actor, item);

    if (item_definitions[definition].on_lying_handler != 0) {
        if ((lying_record = item_cell_groups[
                 item_shared.grid[row][column].floor_list]) != 0)
            handler_result = item_handlers[
                item_definitions[definition].on_lying_handler](lying_record,
                                                               item);
    }

    if (item_definitions[definition].always_handler != 0)
        handler_result = item_handlers[
            item_definitions[definition].always_handler](item, row,
                                                         column);
    return handler_result;
}
