struct terrain_cell {
    unsigned char value;
    unsigned char unused;
};

struct terrain_row {
    struct terrain_cell cells[50];
};

extern int far display_mode;
extern int far view_row;
extern int far view_column;
extern struct terrain_row far *terrain_rows;

int screen_cells[24][20];

int copy_visible_terrain(int width)
{
    register int column;
    register int row;

    if (display_mode != 2) {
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
