/* Random open-position search recovered from MAJIK.EXE. */

extern int cell_accepts_object(int row, int column);
extern int random_below(int upper);
extern int write_message_line(char far *message);

#ifdef QMAJIK_NATIVE_DATA_C0F48
#define findspot_failure_message ((char near *)&nd004 + 16866)
#else
#define findspot_failure_message "fnc1"
#endif

int find_open_position(int far *row, int far *column)
{
    register int radius;
    register int candidate_row;
    int candidate_column;
    int attempts;

    if (cell_accepts_object(*row, *column) != 0)
        return 1;
    radius = 2;
    candidate_row = radius - random_below(radius * 2 - 1) + *row;
    candidate_column = radius - random_below(radius * 2 - 1) + *column;
    attempts = 0;
    while (cell_accepts_object(candidate_row, candidate_column) == 0 &&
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
    write_message_line(findspot_failure_message);
    *row = 0;
    *column = 0;
    return 0;
}
