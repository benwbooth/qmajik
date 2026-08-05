#include "qapi.h"
#include "gstate.h"
/* Creature-glyph refresh for one map square recovered from MAJIK.EXE. */

extern unsigned char floor_list_table;
/* &floor_list_table anchors the list-table region: 4 bytes past the
   floor-list pointer (0x40ACA) sits the pointer to the creature-list
   table (0x40ACE), whose slots hold the creatures standing on squares. */
#define creature_lists \
    (*(qmajik_actor far * far * far *) \
      (&floor_list_table + 4U))
#ifndef __clang__
extern int position_is_in_view();
#endif
#ifndef __clang__
extern int moveto();
#endif
#ifndef __clang__
extern int draw_game_text();
#endif
extern unsigned char video_class;
/* The square's pixel steps across (0x522CB) and down (0x522E3). */
#define tile_step_across \
    (*(int far *)(&video_class + 26U))
#define tile_step_down \
    (*(int far *)(&video_class + 50U))

/* Draw the creature standing on a square: look its record up through the
   grid entry's creature slot; when its glyph (+0x2e) differs from the
   screen cell, rewrite the cell -- drawn in place when on view, otherwise
   only marked changed. */
int update_map_display_cell(int actor_context, int action_record_context,
                            int row, int column)
{
    qmajik_actor far *creature;
    register int square_row;
    register int square_column;

    square_column = column;
    square_row = row;
    creature = creature_lists[
        shared_game_state.grid[square_row][square_column].creature];
    if (creature != 0) {
        if (shared_game_state.screen_cells[square_row][square_column].glyph !=
            creature->glyph) {
            shared_game_state.screen_cells[square_row][square_column].glyph =
                creature->glyph;
            if (position_is_in_view(square_row, square_column)) {
                /* rows step across the screen, columns step down */
                moveto(
                    (square_row - shared_game_state.view_top + 1) *
                        tile_step_across,
                    (square_column - shared_game_state.view_left + 1) *
                        tile_step_down);
                shared_game_state.glyph_echo.bytes[0] =
                    shared_game_state.screen_cells[square_row][square_column]
                        .glyph;
                draw_game_text(0, shared_game_state.glyph_echo.bytes);
            } else {
                shared_game_state.screen_cells[square_row][square_column]
                    .flags |= QMAJIK_TERRAIN_CHANGED;
            }
        }
    }
    return 0;
}
