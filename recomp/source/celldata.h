#ifndef QMAJIK_CELL_DATA_H
#define QMAJIK_CELL_DATA_H

/* Canonical anchors for the three per-square list tables.  Each public
   symbol is the first byte of a four-byte far-pointer slot in CELLDATA.C.
   Typed views belong here so individual source files never invent fallback
   globals merely to satisfy standalone syntax checking. */
extern unsigned char floor_list_table;
extern unsigned char creature_list_table;
extern unsigned char field_groups_anchor;

#define QMAJIK_FLOOR_LIST_TABLE(type) \
    (*(type far * far * near *)&floor_list_table)
#define QMAJIK_CREATURE_LIST_TABLE(type) \
    (*(type far * far * near *)&creature_list_table)
#define QMAJIK_RECORD_LIST_TABLE(type) \
    (*(type far * far * near *)&field_groups_anchor)

#define QMAJIK_FLOOR_SLOT_TABLE(type) \
    (*(type far * near *)&floor_list_table)
#define QMAJIK_CREATURE_SLOT_TABLE(type) \
    (*(type far * near *)&creature_list_table)
#define QMAJIK_RECORD_SLOT_TABLE(type) \
    (*(type far * near *)&field_groups_anchor)

#define QMAJIK_CREATURE_LIST_ANCHOR \
    (*(void far * near *)&creature_list_table)

#endif
