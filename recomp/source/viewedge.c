/* Actor-centered map-edge refresh recovered from MAJIK.EXE. */

/* Creature-record view (catalog 3); only the square is read here. */
struct actor_record {
    struct actor_record far *next;        /* +0x00 chain link */
    struct actor_record far *previous;    /* +0x04 backward link */
    void far *effects;                    /* +0x08 the creature's effect chain */
    void far *owner;                      /* +0x0c */
    void far *quarry;                     /* +0x10 what it has fixed on */
    void far *stats;                      /* +0x14 28-byte stats/kind block */
    void far *spare_pointer_a;            /* +0x18 cleared on reuse; no reader recovered */
    void far *slots;                      /* +0x1c sixteen equipment-slot pointers */
    void far *spare_pointer_b;            /* +0x20 cleared on reuse; no reader recovered */
    int stored_moves;                     /* +0x24 action cost banked instead of acting */
    unsigned char variant;                /* +0x26 variant template it was made from */
    unsigned char kind_index;             /* +0x27 creature-kind index */
    unsigned char level;                  /* +0x28 */
    unsigned char armour;                 /* +0x29 */
    unsigned char shield;                 /* +0x2a */
    unsigned char row;                    /* +0x2b the square it stands on */
    unsigned char column;                 /* +0x2c */
};

extern int clamp_map_row(int row);
extern int clamp_map_column(int column);
#ifdef QMAJIK_EFFECT_TRANSLATION_UNIT
#define refresh_map_edge keep_sight_line_current
#else
extern void refresh_map_edge(int center_row, int center_column,
                             int row, int column);
#endif

/* Refresh the actor's sight ring: run one sight ray from the actor to
   every edge square of the clamped 25-by-25 box around it (12 is the
   sight limit), keeping the screen grid current along each ray. */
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
