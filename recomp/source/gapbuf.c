/* Unnamed text padding and graphics-buffer allocation recovered from MAJIK.EXE. */

#ifndef QMAJIK_M34_STATE_DEFINED
void far *unnamed_buffer;
unsigned int unnamed_buffer_size;
void far *unnamed_buffer_cursor;
int unnamed_buffer_ready;
#endif

extern void far * far farmalloc(unsigned long bytes);
extern int far report_cell_group_failure(char far *name);

int pad_unnamed_text(char far *text)
{
    register int length;

    length = 0;
    while (*text != 0) {
        ++text;
        ++length;
    }
    while (length < 40) {
        *text = ' ';
        ++text;
        ++length;
    }
    *text = 0;
    return 0;
}

int allocate_unnamed_buffer(void)
{
    void far *allocated;

    goto allocate;
retry:
    unnamed_buffer_size = unnamed_buffer_size / 2;
    if (unnamed_buffer_size < 1000)
        report_cell_group_failure("gb1");
allocate:
    allocated = farmalloc((unsigned long)unnamed_buffer_size);
    if (!allocated)
        goto retry;
    unnamed_buffer_cursor = unnamed_buffer = allocated;
    unnamed_buffer_ready = 0;
    return 0;
}
