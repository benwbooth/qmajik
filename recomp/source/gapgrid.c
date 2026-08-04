/* Fixed walled block writer recovered from MAJIK.EXE. */

extern int set_square_kind();

/* Write the walled kind (3) over the fixed sixteen-by-fifteen block at
   rows 46..61, columns 6..20. No caller survives in the recovered
   source; the pass is kept because the original binary carries it. */
int initialize_unnamed_rectangle(void)
{
    int row;
    int column;

    for (row = 46; row < 62; ++row)
        for (column = 6; column < 21; ++column)
            set_square_kind(row, column, 3, 0);
    return 0;
}
