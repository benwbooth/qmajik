/* Even-aligned 4 KiB pool allocator recovered from MAJIK.EXE. */

extern void far *allocate_block(unsigned long bytes);
extern void fatal_text(char far *text);

char far *pool_next;
unsigned pool_remaining;
char message_0303[] = "";

void far *allocate_from_pool(unsigned bytes)
{
    register unsigned size;
    void far *result;

    size = bytes;
    if ((size & 1) != 0)
        ++size;
    if (size > pool_remaining) {
        pool_next = allocate_block(0x1000L);
        if (pool_next == 0)
            fatal_text(message_0303);
        pool_remaining = 0x1000;
    }
    result = pool_next;
    pool_next += size;
    pool_remaining -= size;
    return result;
}
