#include "qapi.h"
#include "actors.h"
/* Expanding-perimeter placement search recovered from MAJIK.EXE. */

#ifndef __clang__
extern int cell_accepts_object(int row, int column);
#endif
#ifndef __clang__
extern void place_cell_payload();
#endif

/* Walk rings of growing radius (1..7) around the actor's square -
   right/left columns first, then bottom/top rows - and drop the
   payload on the first accepting cell; with no taker it lands at 0,0. */
int place_near_actor(actor, payload_offset, payload_segment)
qmajik_actor far *actor;
int payload_offset;
int payload_segment;
{
    int actor_column;
    int row;
    int column;
    register int radius;
    register int actor_row;

    actor_row = actor->row;
    actor_column = actor->column;
    for (radius = 1; radius < QMAJIK_NEARBY_SEARCH_RADIUS_END; ++radius) {
        for (row = actor_row - radius; row <= actor_row + radius; ++row) {
            if (cell_accepts_object(row, actor_column + radius)) {
                place_cell_payload(row, actor_column + radius,
                                   payload_offset, payload_segment);
                return 1;
            }
            if (cell_accepts_object(row, actor_column - radius)) {
                place_cell_payload(row, actor_column - radius,
                                   payload_offset, payload_segment);
                return 1;
            }
        }
        for (column = actor_column - radius;
             column <= actor_column + radius; ++column) {
            if (cell_accepts_object(actor_row + radius, column)) {
                place_cell_payload(actor_row + radius, column,
                                   payload_offset, payload_segment);
                return 1;
            }
            if (cell_accepts_object(actor_row - radius, column)) {
                place_cell_payload(actor_row - radius, column,
                                   payload_offset, payload_segment);
                return 1;
            }
        }
    }
    place_cell_payload(0, 0, payload_offset, payload_segment);
    return 1;
}
