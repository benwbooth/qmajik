/* Unnamed rectangular cell initialization pass recovered from MAJIK.EXE. */

extern int set_cell_kind();

int initialize_unnamed_rectangle(void)
{
    int row;
    int column;

    for (row = 46; row < 62; ++row)
        for (column = 6; column < 21; ++column)
            set_cell_kind(row, column, 3, 0);
    return 0;
}
