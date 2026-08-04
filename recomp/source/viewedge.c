/* Actor-centered map-edge refresh recovered from MAJIK.EXE. */

struct actor_record {
    char unused_00[0x2b];
    unsigned char row;
    unsigned char column;
};

extern int clamp_map_row(int row);
extern int clamp_map_column(int column);
#ifdef QMAJIK_EFFECT_TRANSLATION_UNIT
#define refresh_map_edge keep_sight_line_current
#else
extern void refresh_map_edge(int center_row, int center_column,
                             int row, int column);
#endif

int refresh_actor_view_edges(struct actor_record far *actor)
{
    int top;
    int bottom;
    int left;
    int right;
    register int row;
    register int column;

    top = actor->row - 12;
    top = clamp_map_row(top);
    bottom = actor->row + 12;
    bottom = clamp_map_row(bottom);
    left = actor->column - 12;
    left = clamp_map_column(left);
    right = actor->column + 12;
    right = clamp_map_column(right);

    for (row = top; row <= bottom; ++row) {
        refresh_map_edge(actor->row, actor->column, row, left);
        refresh_map_edge(actor->row, actor->column, row, right);
    }
    for (column = left; column <= right; ++column) {
        refresh_map_edge(actor->row, actor->column, top, column);
        refresh_map_edge(actor->row, actor->column, bottom, column);
    }
    return 0;
}
