#include "gstate.h"
/* Empty map-cell glyph reconstruction recovered from MAJIK.EXE. */

struct mapchar_cell {
    char unused_00[6];
    int terrain_kind;
};

struct mapchar_row {
    struct mapchar_cell cells[50];
};

struct mapchar_display_cell {
    unsigned char glyph;
    unsigned char flags;
};

struct mapchar_display_row {
    struct mapchar_display_cell cells[50];
};

struct mapchar_shared_state {
    char unused_0000[0x60];
    unsigned char output_glyph;
    char unused_0061[0xa7];
    struct mapchar_row far *cells;
    char unused_010c[8];
    int view_row;
    int view_column;
    char unused_0118[0x23];
    struct mapchar_display_row far *display;
};

struct mapchar_terrain_definition {
    unsigned char glyph;
    char unused_01[10];
};

#define shared_mapchar_state \
    (*(struct mapchar_shared_state far *)QMAJIK_GAME_DATA_BASE)
extern unsigned char nd003a;
#define mapchar_terrain_definitions \
    ((struct mapchar_terrain_definition far *)(&nd003a + 16578U))
extern unsigned char display_mode;
#define mapchar_wall_attribute \
    (*(int far *)(&display_mode + 42U))
extern int map_cell_glyph();
#ifndef QMAJIK_COMBAT_TRANSLATION_UNIT
extern int mapchar_special_cell(int row, int column);
#endif
extern int position_is_in_view();
extern int moveto();
extern int draw_game_text();
#define mapchar_row_scale \
    (*(unsigned int far *)(&display_mode + 26U))
#define mapchar_column_scale \
    (*(unsigned int far *)(&display_mode + 50U))

int refresh_empty_mapchar(int unused_first, int unused_second,
                          register int row, register int column)
{
    int terrain_kind;
    int display_code;

    if (shared_mapchar_state.display[row].cells[column].glyph == ' ') {
        terrain_kind =
            shared_mapchar_state.cells[row].cells[column].terrain_kind;
        display_code = map_cell_glyph(row, column);
        if ((terrain_kind != 3 && display_code != 0xdb) ||
            mapchar_special_cell(row, column) == 0) {
            if ((display_code & 0xff) == 0xdb &&
                (display_code >> 8) == mapchar_wall_attribute) {
                shared_mapchar_state.display[row].cells[column].glyph =
                    display_code & 0xff;
            } else {
                shared_mapchar_state.display[row].cells[column].glyph =
                    mapchar_terrain_definitions[terrain_kind].glyph;
            }
            if (position_is_in_view(row, column)) {
                moveto(
                    (row - shared_mapchar_state.view_row + 1) *
                        mapchar_row_scale,
                    (column - shared_mapchar_state.view_column + 1) *
                        mapchar_column_scale);
                shared_mapchar_state.output_glyph =
                    shared_mapchar_state.display[row].cells[column].glyph;
                draw_game_text(0, &shared_mapchar_state.output_glyph);
            } else {
                shared_mapchar_state.display[row].cells[column].flags |= 1;
            }
        }
    }
    return 0;
}
