/* Expanding-perimeter placement search recovered from MAJIK.EXE. */

struct actor_record {
    char unused_00[0x2b];
    unsigned char row;
    unsigned char column;
};

extern int cell_accepts_object(int row, int column);
extern void place_cell_payload();

int link_source_pair(actor, kind, value)
struct actor_record far *actor;
int kind;
int value;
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
            if (cell_accepts_object(row, actor_column + radius)) {
                place_cell_payload(row, actor_column + radius, kind, value);
                return 1;
            }
            if (cell_accepts_object(row, actor_column - radius)) {
                place_cell_payload(row, actor_column - radius, kind, value);
                return 1;
            }
        }
        for (column = actor_column - radius;
             column <= actor_column + radius; ++column) {
            if (cell_accepts_object(actor_row + radius, column)) {
                place_cell_payload(actor_row + radius, column, kind, value);
                return 1;
            }
            if (cell_accepts_object(actor_row - radius, column)) {
                place_cell_payload(actor_row - radius, column, kind, value);
                return 1;
            }
        }
    }
    place_cell_payload(0, 0, kind, value);
    return 1;
}
