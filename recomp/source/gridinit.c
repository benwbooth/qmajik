/* Whole-grid clearing and border construction recovered from MAJIK.EXE. */

extern void set_cell(int row, int column, int value);
extern void set_cell_kind(int row, int column, int kind, int level);
extern int far current_level;

int clear_all_cells(void)
{
    register int row;
    register int column;

    for (row = 0; row < 100; ++row)
        for (column = 0; column < 50; ++column)
            set_cell(row, column, 0);
    return 0;
}

int build_map_border(void)
{
    register int index;

    for (index = 0; index < 100; ++index) {
        set_cell_kind(index, 0, 8, current_level);
        set_cell_kind(index, 49, 8, current_level);
    }
    for (index = 0; index < 50; ++index) {
        set_cell_kind(0, index, 8, current_level);
        set_cell_kind(99, index, 8, current_level);
    }
    return 0;
}
