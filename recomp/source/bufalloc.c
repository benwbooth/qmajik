#include "qapi.h"
#include "qconst.h"
/* Fixed-width text padding and the shared far-buffer allocator. */

#ifndef QMAJIK_PARLEY_BUFFER_STATE_DEFINED
void far *shared_far_buffer;
unsigned int shared_far_buffer_size;
void far *shared_far_buffer_cursor;
int shared_far_buffer_ready;
#endif

#ifndef __clang__
extern void far * far farmalloc(unsigned long bytes);
#endif
#ifndef __clang__
extern int far report_cell_group_failure(char far *name);
#endif

/* Pad the string with spaces through one complete display line. */
int pad_line_to_forty(char far *text)
{
    register int length;

    length = 0;
    while (*text != 0) {
        ++text;
        ++length;
    }
    while (length < QMAJIK_TEXT_LINE_COLUMNS) {
        *text = ' ';
        ++text;
        ++length;
    }
    *text = 0;
    return 0;
}

/* Claim the shared far buffer: try 32000 bytes and halve on failure;
   under a thousand bytes the "gb1" failure is reported.  The cursor
   starts at the base and the ready flag is cleared. */
int allocate_shared_far_buffer(void)
{
    void far *allocated;

    goto allocate;
retry:
    shared_far_buffer_size = shared_far_buffer_size /
                             QMAJIK_BUFFER_RETRY_DIVISOR;
    if (shared_far_buffer_size < QMAJIK_MINIMUM_FAR_BUFFER_BYTES)
        report_cell_group_failure("gb1");
allocate:
    allocated = farmalloc((unsigned long)shared_far_buffer_size);
    if (!allocated)
        goto retry;
    shared_far_buffer_cursor = shared_far_buffer = allocated;
    shared_far_buffer_ready = 0;
    return 0;
}
