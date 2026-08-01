/* Random helpers recovered from the adjacent routines at 0x07A53/0x07A8D. */

extern int random_word(void);

int random_below(int upper)
{
    long value;

    if (upper == 0)
        return 1;
    value = random_word();
    return (int)(value % upper) + 1;
}

int random_centered(int base, int width)
{
    return random_below(width) + base - width / 2;
}
