#include "qapi.h"
#include "gstate.h"
/* Blanked screen-cell glyph reconstruction recovered from MAJIK.EXE. */

/* One screen cell: glyph plus change/seen flag bits. */
/*
 * View of the game-state block at DS 4057 (flat 0x40570); offsets follow
 * recomp/NAMING-catalog.md section 11.  The draw-through glyph byte, the
 * grid, the view corner and the screen grid are read here.
 */

/* One 11-byte kind-glyph entry; only the glyph byte is read here. */
struct mapchar_terrain_definition {
    unsigned char glyph;
    unsigned char rest[10];             /* rest of the eleven-byte entry, not read here */
};

extern unsigned char item_definition_data;
/* Kind-indexed 11-byte glyph entries at item_definition_data+16578 (flat 0x44BA2). */
#define mapchar_terrain_definitions \
    ((struct mapchar_terrain_definition far *)(&item_definition_data + 16578U))
extern unsigned char video_class;
/* video_class is the video-class byte at flat 0x522B1; 42 bytes past it
   sits the inner colour word (0x522DB) walls are drawn in. */
#define mapchar_inner_colour \
    (*(int far *)(&video_class + 42U))
#ifndef __clang__
extern int map_cell_glyph();
#endif
#ifndef QMAJIK_COMBAT_TRANSLATION_UNIT
#ifndef __clang__
extern int mapchar_special_cell(int row, int column);
#endif
#endif
#ifndef __clang__
extern int position_is_in_view();
#endif
#ifndef __clang__
extern int moveto();
#endif
#ifndef __clang__
extern int draw_game_text();
#endif
/* The square's pixel steps across (0x522CB) and down (0x522E3). */
#define mapchar_step_across \
    (*(unsigned int far *)(&video_class + 26U))
#define mapchar_step_down \
    (*(unsigned int far *)(&video_class + 50U))

/* Rebuild a blanked screen cell: when the square's screen glyph is a
   space, restore it -- a wall glyph drawn in the inner colour is
   kept, anything else takes its terrain kind's glyph from the glyph-entry
   table.  Kind-3 squares still showing a wall stay blank while their
   whole neighbourhood is kind 3 (mapchar_special_cell resolves to
   map_neighborhood_is_walled in this unit).  On-view squares are redrawn
   in place; off-view ones only marked changed. */
int refresh_empty_mapchar(int actor_context, int action_record_context,
                          register int row, register int column)
{
    int terrain;
    int glyph_word;

    if (shared_game_state.screen_cells[row][column].glyph == ' ') {
        terrain =
            shared_game_state.grid[row][column].terrain;
        glyph_word = map_cell_glyph(row, column);
        if ((terrain != QMAJIK_TERRAIN_WALLED &&
             glyph_word != QMAJIK_WALL_GLYPH) ||
            mapchar_special_cell(row, column) == 0) {
            /* glyph in the low byte, its attribute in the high byte */
            if ((glyph_word & QMAJIK_LOW_BYTE_MASK) == QMAJIK_WALL_GLYPH &&
                (glyph_word >> 8) == mapchar_inner_colour) {
                shared_game_state.screen_cells[row][column].glyph =
                    glyph_word & QMAJIK_LOW_BYTE_MASK;
            } else {
                shared_game_state.screen_cells[row][column].glyph =
                    mapchar_terrain_definitions[terrain].glyph;
            }
            if (position_is_in_view(row, column)) {
                /* rows step across the screen, columns step down */
                moveto(
                    (row - shared_game_state.view_top + 1) *
                        mapchar_step_across,
                    (column - shared_game_state.view_left + 1) *
                        mapchar_step_down);
                shared_game_state.glyph_echo.bytes[0] =
                    shared_game_state.screen_cells[row][column].glyph;
                draw_game_text(0, shared_game_state.glyph_echo.bytes);
            } else {
                shared_game_state.screen_cells[row][column].flags |=
                    QMAJIK_DISPLAY_CELL_CHANGED;
            }
        }
    }
    return 0;
}
