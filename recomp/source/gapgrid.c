/* Unnamed rectangular cell initialization pass recovered from MAJIK.EXE. */

extern int far cell_accepts_object(int row, int column, int kind, int value);

int initialize_unnamed_rectangle(void)
{
    int row;
    int column;

    for (row = 46; row < 62; ++row)
        for (column = 6; column < 21; ++column)
            cell_accepts_object(row, column, 3, 0);
    return 0;
}
