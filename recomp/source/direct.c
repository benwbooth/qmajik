int __abs__(int value);

#ifdef QMAJIK_NATIVE_DATA_C041
#define direction_columns (*(int near (*)[10])QMAJIK_ND000_ADDRESS(16))
#define direction_rows (*(int near (*)[10])QMAJIK_ND000_ADDRESS(36))
#else
int direction_columns[10];
int direction_rows[10];
#endif

int direction_from_delta(int row_delta, int column_delta)
{
    register int row;
    register int column;
    int row_sign;
    int column_sign;

    if (row_delta == 0) {
        row_sign = 0;
    } else {
        row_sign = row_delta / __abs__(row_delta);
    }
    if (column_delta == 0) {
        column_sign = 0;
    } else {
        column_sign = column_delta / __abs__(column_delta);
    }
    for (row = 1; row < 10; ++row) {
        for (column = 1; column < 10; ++column) {
            if (direction_rows[row] == row_sign &&
                direction_columns[column] == column_sign &&
                row == column && row != 5)
                return row;
        }
    }
    return 0;
}
