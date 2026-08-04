#include "gstate.h"
struct terrain_cell {
    unsigned char value;
    unsigned char unused;
};

struct terrain_row {
    struct terrain_cell cells[50];
};

extern unsigned char display_mode;
#define display_mode_value (*(int far *)&display_mode)
#define view_row (*(int far *)(QMAJIK_GAME_DATA_BASE + 276U))
#define view_column (*(int far *)(QMAJIK_GAME_DATA_BASE + 278U))
#define terrain_rows \
    (*(struct terrain_row far * near *)(QMAJIK_GAME_DATA_BASE + 315U))

#ifdef QMAJIK_NATIVE_DATA_MENU
#define screen_cells \
    (*(int near (*)[24][20])((unsigned char near *)&nd005 + 3782))
#else
int screen_cells[24][20];
#endif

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
                            .cells[view_column + column].value;
            }
        }
    }
    return 0;
}

#undef terrain_rows
#undef view_column
#undef view_row
#undef display_mode_value
