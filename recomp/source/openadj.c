/* Three-direction open-cell predicate recovered from MAJIK.EXE. */

extern int far direction_columns[];
extern int far direction_rows[];
extern int cell_is_open(int row, int column);

int opposite_directions[10] = {0, 9, 8, 7, 6, 5, 4, 3, 2, 1};

int has_two_open_directions(int row, int column, int direction)
{
    register int count;
    register int test_direction;

    test_direction = direction;
    count = 0;
    count += cell_is_open(row, column);
    count += cell_is_open(
        row + direction_rows[test_direction],
        column + direction_columns[test_direction]);
    count += cell_is_open(
        row + direction_rows[opposite_directions[test_direction]],
        column + direction_columns[opposite_directions[test_direction]]);
    count = count < 2 ? 0 : 1;
    return count;
}
