/*
 * Turbo C 2.x far-pointer expression probe.  These variants distinguish
 * source-level spellings that are ABI-equivalent but not codegen-equivalent.
 */

struct entry {
    unsigned char bytes[26];
};

static unsigned index;
static struct entry table[1];

struct entry far *far zero_pointer_cast(void)
{
    return (struct entry far *)(unsigned long)0L;
}

struct entry far *far zero_pointer_direct(void)
{
    return (struct entry far *)0;
}

struct entry far *far indexed_address(void)
{
    return &table[index];
}

struct entry far *far indexed_far_arithmetic(void)
{
    return (struct entry far *)
        ((unsigned char far *)table + index * sizeof(struct entry));
}

unsigned long far zero_long(void)
{
    return 0L;
}

unsigned long far indexed_long_address(void)
{
    return (unsigned long)&table[index];
}
