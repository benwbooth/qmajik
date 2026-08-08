#ifndef QMAJIK_CELL_PATH_INTERNALS_H
#define QMAJIK_CELL_PATH_INTERNALS_H

#define add_cell_payload(row, column, payload) \
    add_actor_to_cell((row), (column), (payload))

/* List-table roots are declared with their semantic pointer types by
   celldata.h; callers access floor_item_lists, cell_actor_lists, and
   cell_record_lists directly. */

#endif
