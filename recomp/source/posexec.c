#include "qapi.h"
#include "effects.h"
#include "gstate.h"
#include "display.h"
/* Positioned-record callback execution recovered from MAJIK.EXE. */

#ifndef QMAJIK_POSEXEC_COMMON
#define QMAJIK_POSEXEC_COMMON

typedef int (far *position_handler)();

#ifdef QMAJIK_TYPEDATA_EXTERNAL
#include "typeview.h"
#define position_action_definitions \
    ((qmajik_action_definition near *)QMAJIK_TYPE_BYTES)
#define position_handlers ((position_handler near *)(QMAJIK_TYPE_BYTES + 5841))
#else
qmajik_action_definition position_action_definitions[177];
position_handler position_handlers[1];
#endif

extern unsigned char floor_list_table;
extern unsigned char video_class;
#define position_shared shared_game_state
#define position_screen                                            \
    (*(qmajik_display_runtime far *)                                \
         ((unsigned char far *)&video_class - QMAJIK_DISPLAY_SETUP_PREFIX_BYTES))
#define position_object_groups \
    (*(void far * far * near *)&floor_list_table)
#define position_actor_groups \
    (*(void far * far * near *)(&floor_list_table + 4U))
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

#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_PRIMARY
/* Run an action's handlers at a positioned record's own square: draw
   the definition's glyph when the square is in the hero's view and
   sight, then run the on-creature, on-lying, and always handlers.
   A freed record (flags 0x80) is skipped.  The position parameter is
   reused to hold the lying record, as in the original. */
int execute_position_callbacks(qmajik_item far *position,
                               qmajik_pool_record far *action)
{
    unsigned char glyph;
    void far *creature_record;
    int handler_result;
    register unsigned definition;
    register int row;
    int column;

    if (position->flags == QMAJIK_RECORD_FREED)
        return 0;

    row = position->row;
    column = position->column;
    glyph = position_action_definitions[
        action->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK].glyph;
    definition = action->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK;
    handler_result = 0;

    if (glyph != 0 &&
        position_is_in_view(row, column) != 0 &&
        can_see_coordinate(position_shared.hero,
                                row, column) != 0) {
        moveto(
            (position->row - position_shared.view_top + 1) *
                position_screen.cell_width,
            (position->column - position_shared.view_left + 1) *
                position_screen.cell_height);
        position_shared.glyph_echo.bytes[0] = glyph;
        draw_game_text(0, &position_shared.glyph_echo.bytes[0]);
        position_shared.screen_cells[position->row][position->column].glyph =
            position_shared.glyph_echo.bytes[0];
        position_shared.screen_cells[position->row][position->column].flags |= 1;
    }

    if (position_action_definitions[definition].on_creature_handler != 0) {
        if ((creature_record = position_actor_groups[
                 position_shared.grid[row][column].creature]) != 0)
            handler_result = position_handlers[
                position_action_definitions[definition].on_creature_handler](
                    creature_record, action);
    }

    if (position_action_definitions[definition].on_lying_handler != 0) {
        if ((position = position_object_groups[
                 position_shared.grid[row][column].floor_list]) != 0)
            handler_result = position_handlers[
                position_action_definitions[definition].on_lying_handler](
                    position, action);
    }

    if (position_action_definitions[definition].always_handler != 0)
        handler_result = position_handlers[
            position_action_definitions[definition].always_handler](
                action, row, column);
    return handler_result;
}
#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_SECONDARY
/* Run an action's handlers at one marked map square (bit 2 of the
   screen-grid attribute): draw the definition's glyph when the square
   is in the hero's view and sight, run the on-creature, on-lying, and
   always handlers, then clear the mark. */
int execute_cell_position_callbacks(register int row, register int column,
                                    qmajik_pool_record far *action)
{
    unsigned char glyph;
    void far *creature_record;
    void far *lying_record;
    int handler_result;

    glyph = position_action_definitions[
        action->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK].glyph;
    if ((position_shared.screen_cells[row][column].flags & 2) != 0) {
        if (glyph != 0 &&
            position_is_in_view(row, column) != 0 &&
            can_see_coordinate(position_shared.hero,
                                    row, column) != 0) {
            moveto(
                (row - position_shared.view_top + 1) *
                    position_screen.cell_width,
                (column - position_shared.view_left + 1) *
                    position_screen.cell_height);
            position_shared.glyph_echo.bytes[0] = glyph;
            draw_game_text(position_screen.effect_glyph_colour,
                           &position_shared.glyph_echo.bytes[0]);
            position_shared.screen_cells[row][column].glyph =
                position_shared.glyph_echo.bytes[0];
            position_shared.screen_cells[row][column].flags |= 1;
        }

        if (position_action_definitions[
                action->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK].on_creature_handler != 0) {
            if ((creature_record = position_actor_groups[
                     position_shared.grid[row][column].creature]) != 0)
                handler_result = position_handlers[position_action_definitions[
                    action->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK].on_creature_handler](
                        creature_record, action);
        }

        if (position_action_definitions[
                action->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK].on_lying_handler != 0) {
            if ((lying_record = position_object_groups[
                     position_shared.grid[row][column].floor_list]) != 0)
                handler_result = position_handlers[position_action_definitions[
                    action->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK].on_lying_handler](
                        lying_record, action);
        }

        if (position_action_definitions[
                action->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK].always_handler != 0)
            handler_result = position_handlers[position_action_definitions[
                action->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK].always_handler](
                    action, row, column);

        position_shared.screen_cells[row][column].flags &=
            QMAJIK_CLEAR_BYTE_BIT_1_MASK;
    }
    return handler_result;
}
#endif
