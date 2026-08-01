/*
 * Small generated-code fingerprint corpus for Turbo C 2.x.
 *
 * These functions are intentionally independent of the runtime libraries so
 * their .OBJ code records expose compiler choices rather than linker choices.
 * Add constructs here only when the comparison tooling can explain why they
 * discriminate candidates.
 */

int probe_add(int left, int right)
{
    return left + right;
}

unsigned probe_branch(unsigned value, unsigned limit)
{
    if (value > limit)
        return value - limit;
    return limit - value;
}

unsigned probe_loop(unsigned far *values, unsigned count)
{
    unsigned total = 0;

    while (count-- != 0)
        total += *values++;
    return total;
}

unsigned probe_switch(unsigned value)
{
    switch (value) {
    case 0:
        return 0x1111;
    case 1:
        return 0x2222;
    case 4:
        return 0x4444;
    default:
        return 0xffff;
    }
}

long probe_long_multiply(long left, long right)
{
    return left * right;
}
