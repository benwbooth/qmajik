struct terrain_cell {
    unsigned char glyph;
    unsigned char flags;
};

struct terrain_row {
    struct terrain_cell cells[50];
};

struct terrain_row far *terrain_grid;

int clear_terrain_grid(void)
{
    int row;
    int column;

    for (row = 0; row < 100; ++row) {
        for (column = 0; column < 50; ++column) {
            terrain_grid[row].cells[column].glyph = ' ';
            terrain_grid[row].cells[column].flags |= 1;
        }
    }
    return 0;
}

int mark_terrain_grid(void)
{
    int row;
    int column;

    for (row = 0; row < 100; ++row)
        for (column = 0; column < 50; ++column)
            terrain_grid[row].cells[column].flags |= 1;
    return 0;
}

struct map_cell {
    char unused[6];
    int state;
};

struct map_row {
    struct map_cell cells[50];
};

extern struct map_row far *map_grid;

int normalize_map_state_six(void)
{
    int row;
    int column;

    for (row = 0; row < 100; ++row) {
        for (column = 0; column < 50; ++column) {
            if (map_grid[row].cells[column].state == 6)
                map_grid[row].cells[column].state = 2;
        }
    }
    return 0;
}

int normalize_inner_map_state_eight(void)
{
    int row;
    int column;

    for (row = 1; row < 99; ++row) {
        for (column = 1; column < 49; ++column) {
            if (map_grid[row].cells[column].state == 8)
                map_grid[row].cells[column].state = 3;
        }
    }
    return 0;
}

int map_neighborhood_is_three(int row, int column)
{
    int row_offset;
    int column_offset;

    for (row_offset = -1; row_offset < 2; ++row_offset) {
        for (column_offset = -1; column_offset < 2; ++column_offset) {
            if (map_grid[row + row_offset].cells[column + column_offset].state != 3)
                return 0;
        }
    }
    return 1;
}

int map_has_opposite_open_neighbors(int row, int column)
{
    int state;

    return (((state = map_grid[row + 1].cells[column].state) == 3 || state == 8) &&
            ((state = map_grid[row - 1].cells[column].state) == 3 || state == 8)) ||
           (((state = map_grid[row].cells[column + 1].state) == 3 || state == 8) &&
            ((state = map_grid[row].cells[column - 1].state) == 3 || state == 8));
}
