/* Unnamed randomized direction selector recovered from MAJIK.EXE. */

struct gapdir_actor {
    char unused_00[43];
    unsigned char row;
    unsigned char column;
};

#ifndef QMAJIK_DIRECTION_TRANSLATION_UNIT
int direction_columns[10];
int direction_rows[10];
extern int far direction_from_delta(int row_delta, int column_delta);
#endif
extern int far cell_accepts_object();
extern int far rand(void);

int choose_unnamed_direction(struct gapdir_actor far *actor,
                             struct gapdir_actor far *target)
{
    int row_delta;
    int column_delta;
    int direction;
    int attempts;

    row_delta = actor->row - target->row;
    column_delta = actor->column - target->column;
    direction = direction_from_delta(row_delta, column_delta);
    attempts = 0;
    while (cell_accepts_object(actor->row + direction_rows[direction],
                               actor->column + direction_columns[direction]) == 0
           && attempts < 16) {
        while ((direction = (rand() % 9) * 2 + 1) != 5)
            ;
        ++attempts;
    }
    if (attempts < 16)
        return direction;
    return 0;
}
