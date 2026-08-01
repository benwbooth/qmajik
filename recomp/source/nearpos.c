/* Expanding-perimeter placement search recovered from MAJIK.EXE. */

struct actor_record {
    char unused_00[0x2b];
    unsigned char row;
    unsigned char column;
};

extern int position_accepts_record(int row, int column);
extern void place_record_at(int row, int column, int kind, int value);

int find_and_place_near_actor(struct actor_record far *actor,
                              int kind, int value)
{
    int actor_column;
    int row;
    int column;
    register int radius;
    register int actor_row;

    actor_row = actor->row;
    actor_column = actor->column;
    for (radius = 1; radius < 8; ++radius) {
        for (row = actor_row - radius; row <= actor_row + radius; ++row) {
            if (position_accepts_record(row, actor_column + radius)) {
                place_record_at(row, actor_column + radius, kind, value);
                return 1;
            }
            if (position_accepts_record(row, actor_column - radius)) {
                place_record_at(row, actor_column - radius, kind, value);
                return 1;
            }
        }
        for (column = actor_column - radius;
             column <= actor_column + radius; ++column) {
            if (position_accepts_record(actor_row + radius, column)) {
                place_record_at(actor_row + radius, column, kind, value);
                return 1;
            }
            if (position_accepts_record(actor_row - radius, column)) {
                place_record_at(actor_row - radius, column, kind, value);
                return 1;
            }
        }
    }
    place_record_at(0, 0, kind, value);
    return 1;
}
