#include "qapi.h"
/* Even-aligned 4 KiB pool allocator recovered from MAJIK.EXE. */

#ifndef __clang__
extern void far *farmalloc(unsigned long bytes);
#endif
#ifndef __clang__
extern int report_cell_group_failure(char far *text);
#endif

enum pool_allocation_rule {
    POOL_ALLOCATION_BLOCK_BYTES = 4096
};

#define POOL_ODD_BYTE_MASK 0x0001U

/* The arena head opens this unit's data block (image 0x4_C590,
   catalog 15): the bump pointer at +0, the bytes left at +4. */
#ifdef QMAJIK_ITEM_COMMAND_DATA_OWNER
#define pool_next \
    (*(char far * near *)((unsigned char near *)&item_command_data + 0))
#define pool_remaining \
    (*(unsigned near *)((unsigned char near *)&item_command_data + 4))
#define pool_out_of_memory ((char near *)&item_command_data + 771)
#else
char far *pool_next;
unsigned pool_remaining;
char pool_out_of_memory[] = "out of memory";
#endif

/* Hand out the bytes (rounded up to even) from the current block,
   fetching a fresh 4 KiB block from farmalloc when the remainder runs
   short; a failed fetch reports "out of memory" as fatal text. */
void far *allocate_from_pool(unsigned bytes)
{
    register unsigned size;
    void far *allocated_block;

    size = bytes;
    if ((size & POOL_ODD_BYTE_MASK) != 0)
        ++size;
    if (size > pool_remaining) {
        pool_next = farmalloc((unsigned long)POOL_ALLOCATION_BLOCK_BYTES);
        if (pool_next == 0)
            report_cell_group_failure(pool_out_of_memory);
        pool_remaining = POOL_ALLOCATION_BLOCK_BYTES;
    }
    allocated_block = pool_next;
    pool_next += size;
    pool_remaining -= size;
    return allocated_block;
}
