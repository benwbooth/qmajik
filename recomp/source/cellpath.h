#ifndef QMAJIK_CELL_PATH_INTERNALS_H
#define QMAJIK_CELL_PATH_INTERNALS_H

#define add_cell_payload(row, column, payload)                 \
    add_actor_to_cell(                                         \
        (row), (column), (struct added_actor far *)(payload))

/* Record, creature, and floor list tables owned by celldata.c. */
#define floor_object_table QMAJIK_RECORD_LIST_TABLE(qmajik_item)
#define creature_list_table_anchor QMAJIK_CREATURE_LIST_ANCHOR
#define object_table QMAJIK_FLOOR_LIST_TABLE(qmajik_item)

#endif
