/* Random helpers recovered from the adjacent routines at 0x07A53/0x07A8D. */

extern int random_word(void);

int random_below(int upper)
{
    long random_sample;

    if (upper == 0)
        return 1;
    random_sample = random_word();
    return (int)(random_sample % upper) + 1;
}

int centred_roll(int base, int width)
{
    return random_below(width) + base - width / 2;
}
