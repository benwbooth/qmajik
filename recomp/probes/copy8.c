/*
 * Source-shape probes for GRAPHC getfillpattern's eight-byte far copy.
 * These are evidence probes, not recovered game source.
 */

static char held[8];

void far indexed(char far *destination)
{
    int i;
    for (i = 0; i < 8; ++i)
        destination[i] = held[i];
}

void far pointers(char far *destination)
{
    char _ds *source = held;
    char _ds *past = held + 8;
    while (source != past)
        *destination++ = *source++;
}

void far counted(char far *destination)
{
    char _ds *source = held;
    unsigned count = 8;
    while (count-- != 0)
        *destination++ = *source++;
}

void far registers(char far *destination)
{
    register char _ds *source = held;
    register unsigned count = 8;
    while (count-- != 0)
        *destination++ = *source++;
}

void far do_copy(char far *destination)
{
    register char _ds *source = held;
    register unsigned count = 8;
    do {
        *destination++ = *source++;
    } while (--count != 0);
}
