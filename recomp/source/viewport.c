#include "gstate.h"
/* Map-view snapshot before a menu page, recovered from MAJIK.EXE. */

/* One cell of the character/terrain grid at 0x4_06AB: glyph plus an
   attribute byte (seen bit 2, changed bit 1). */
struct terrain_cell {
    unsigned char glyph;
    unsigned char attribute;
};

struct terrain_row {
    struct terrain_cell cells[50];
};

extern unsigned char display_mode;
#define display_mode_value (*(int far *)&display_mode)
/* The view corner (0x4_0684/0x4_0686). */
#define view_row (*(int far *)(QMAJIK_GAME_DATA_BASE + 276U))
#define view_column (*(int far *)(QMAJIK_GAME_DATA_BASE + 278U))
/* The terrain grid pointer at DGROUP+0x13b (0x4_06AB). */
#define terrain_rows \
    (*(struct terrain_row far * near *)(QMAJIK_GAME_DATA_BASE + 315U))

#ifdef QMAJIK_NATIVE_DATA_MENU
#define screen_cells \
    (*(int near (*)[24][20])((unsigned char near *)&nd005 + 3782))
#else
int screen_cells[24][20];
#endif

/* Copy the glyphs a menu page will cover into the save buffer at
   nd005+3782, one word a square, for redraw_screen_rows to restore.
   Map rows run across the screen, so the inner loop walks the 24 view
   rows and `width` counts the covered view columns; squares past the
   map's edge save as blanks. Video class 2 rebuilds its view instead
   and skips the copy. */
int copy_visible_terrain(int width)
{
    register int column;
    register int row;

    if (display_mode_value != 2) {
        for (column = 0; column < width; ++column) {
            for (row = 0; row < 24; ++row) {
                if (view_row + row > 99 || view_column + column > 49)
                    screen_cells[row][column] = 0x20;
                else
                    screen_cells[row][column] =
                        terrain_rows[view_row + row]
                            .cells[view_column + column].glyph;
            }
        }
    }
    return 0;
}

#undef terrain_rows
#undef view_column
#undef view_row
#undef display_mode_value
