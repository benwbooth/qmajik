#ifndef QMAJIK_MAP_WALK_INTERNALS_H
#define QMAJIK_MAP_WALK_INTERNALS_H

/* Linker anchor for the floor-list table at flat address 0x40ACA. */
extern unsigned char floor_list_table;
#define mapwalk_object_heads \
    (*(void far * far * far *)&floor_list_table)

#endif
