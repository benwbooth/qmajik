#include "qapi.h"
#include "actors.h"
/* Actor-centered map-edge refresh recovered from MAJIK.EXE. */

#ifndef __clang__
extern int clamp_map_row(int row);
#endif
#ifndef __clang__
extern int clamp_map_column(int column);
#endif
#ifdef QMAJIK_EFFECT_TRANSLATION_UNIT
#define refresh_map_edge keep_sight_line_current
#else
#ifndef __clang__
extern void refresh_map_edge(int center_row, int center_column,
                             int row, int column);
#endif
#endif

/* Refresh the actor's sight ring: run one sight ray from the actor to
   every edge square of the clamped 25-by-25 box around it (12 is the
   sight limit), keeping the screen grid current along each ray. */
int refresh_actor_view_edges(qmajik_actor far *actor)
{
    int top;
    int bottom;
    int left;
    int right;
    register int row;
    register int column;

    top = actor->row - QMAJIK_ACTOR_SIGHT_RADIUS;
    top = clamp_map_row(top);
    bottom = actor->row + QMAJIK_ACTOR_SIGHT_RADIUS;
    bottom = clamp_map_row(bottom);
    left = actor->column - QMAJIK_ACTOR_SIGHT_RADIUS;
    left = clamp_map_column(left);
    right = actor->column + QMAJIK_ACTOR_SIGHT_RADIUS;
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
