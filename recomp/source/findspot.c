/* Random open-position search recovered from MAJIK.EXE. */

extern int position_is_available(int row, int column);
extern int random_below(int upper);
extern int write_message_line(char far *text);

int find_open_position(int far *row, int far *column)
{
    register int radius;
    register int candidate_row;
    int candidate_column;
    int attempts;

    if (position_is_available(*row, *column) != 0)
        return 1;
    radius = 2;
    candidate_row = radius - random_below(radius * 2 - 1) + *row;
    candidate_column = radius - random_below(radius * 2 - 1) + *column;
    attempts = 0;
    while (position_is_available(candidate_row, candidate_column) == 0 &&
           radius < 65) {
        if (attempts < 32) {
            candidate_row = radius - random_below(radius * 2 - 1) + *row;
            candidate_column =
                radius - random_below(radius * 2 - 1) + *column;
            ++attempts;
        } else {
            radius += 2;
            attempts = 0;
        }
    }
    if (radius < 65) {
        *row = candidate_row;
        *column = candidate_column;
        return 1;
    }
    write_message_line("fnc1");
    *row = 0;
    *column = 0;
    return 0;
}
