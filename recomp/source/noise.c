#include "qconst.h"
/* Random PC-speaker noise effect recovered from MAJIK.EXE. */

#ifdef QMAJIK_TEXT_TRANSLATION_UNIT
extern int rand(void);
#define NOISE_RANDOM() ((unsigned)rand())
#else
extern unsigned rand(void);
#define NOISE_RANDOM() rand()
#endif
extern void sound(qmajik_speaker_frequency frequency);
extern void nosound(void);
#ifdef QMAJIK_TEXT_TRANSLATION_UNIT
extern unsigned int near machine_pace;
#define tick_divisor machine_pace
#else
unsigned tick_divisor;
#endif

/*
 * Random speaker noise: duration/divisor samples drawn uniformly from
 * [base - width/2, base - width/2 + width), then silence.  The divisor
 * is the machine-speed class from the boot calibration.
 */
int play_random_noise(qmajik_speaker_frequency base,
                      qmajik_noise_width width,
                      qmajik_sound_duration duration)
{
    register unsigned count;

    for (count = 0; count < duration / tick_divisor; ++count)
        sound(NOISE_RANDOM() % width + base - (width >> 1));
    nosound();
    return 0;
}
