#include "qapi.h"
#include "gstate.h"
/* Map-view snapshot before a menu page, recovered from MAJIK.EXE. */

extern unsigned char video_class;
enum terrain_snapshot_rule {
    TERRAIN_SNAPSHOT_REBUILD_VIDEO_CLASS = 2
};
#define display_mode_value (*(int far *)&video_class)
/* The view corner (0x4_0684/0x4_0686). */
#define view_row (*(int far *)(QMAJIK_GAME_DATA_BASE + 276U))
#define view_column (*(int far *)(QMAJIK_GAME_DATA_BASE + 278U))
/* The terrain grid pointer at DGROUP+0x13b (0x4_06AB). */
#define terrain_rows \
    (*(qmajik_display_grid_row far * near *)(QMAJIK_GAME_DATA_BASE + QMAJIK_TERRAIN_POINTER_OFFSET))

#ifdef QMAJIK_NATIVE_DATA_MENU
#define screen_cells \
    (*(int near (*)[QMAJIK_SCREEN_CELL_COLUMNS][QMAJIK_SCREEN_CELL_ROWS])((unsigned char near *)&menu_display_data + 3782))
#else
int screen_cells[QMAJIK_SCREEN_CELL_COLUMNS][QMAJIK_SCREEN_CELL_ROWS];
#endif

/* Copy the glyphs a menu page will cover into the save buffer at
   menu_display_data+3782, one word a square, for redraw_screen_rows to restore.
   Map rows run across the screen, so the inner loop walks the 24 view
   rows and `width` counts the covered view columns; squares past the
   map's edge save as blanks. Video class 2 rebuilds its view instead
   and skips the copy. */
int copy_visible_terrain(int width)
{
    register int column;
    register int row;

    if (display_mode_value != TERRAIN_SNAPSHOT_REBUILD_VIDEO_CLASS) {
        for (column = 0; column < width; ++column) {
            for (row = 0; row < QMAJIK_SCREEN_CELL_COLUMNS; ++row) {
                if (view_row + row > QMAJIK_LAST_MAP_ROW || view_column + column > QMAJIK_LAST_MAP_COLUMN)
                    screen_cells[row][column] = ' ';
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
