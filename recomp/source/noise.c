/* Random PC-speaker noise effect recovered from MAJIK.EXE. */

extern unsigned raw_random(void);
extern void start_tone(int frequency);
extern void stop_tone(void);
unsigned tick_divisor;

int play_random_noise(int base, unsigned width, unsigned duration)
{
    register unsigned count;

    for (count = 0; count < duration / tick_divisor; ++count)
        start_tone(raw_random() % width + base - (width >> 1));
    stop_tone();
    return 0;
}
