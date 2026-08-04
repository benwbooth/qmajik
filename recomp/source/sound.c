/* PC-speaker sound-effect dispatcher recovered from MAJIK.EXE. */

#ifdef QMAJIK_TEXT_TRANSLATION_UNIT
extern int near option_sound_enabled;
extern unsigned int near machine_pace;
#define sound_enabled option_sound_enabled
#define sound_speed_divisor machine_pace
#else
int sound_enabled;
/* Stands in for the pictures-option word that separates the sound
   switch from the speed divisor in the umbrella TU's data layout. */
char unused_sound_state[2];
unsigned int sound_speed_divisor;
#endif

extern int play_random_noise();
extern int play_tone_sweep();
extern int play_alternating_tones();
extern int rand(void);
extern void sound(int frequency);
extern void nosound(void);
extern void delay(int ticks);
extern int bioskey(int mode);

/*
 * Play PC-speaker effect 0..20, each built from random-noise bursts
 * (play_random_noise), tone sweeps, and alternating tones.  Effects
 * 11, 12, and 14 divide their length by the machine-speed class;
 * 18 and 20 poll the keyboard so a keypress cuts them short.
 */
int play_sound_effect(int effect)
{
    register unsigned int count;

    if (sound_enabled == 0)
        return 0;

    switch (effect) {
        case 0:
            play_random_noise(500, 200, 120);
            play_random_noise(200, 100, 180);
            play_random_noise(100, 50, 300);
            delay(40);
            play_random_noise(500, 200, 120);
            play_random_noise(200, 100, 180);
            play_random_noise(100, 50, 300);
            break;

        case 1:
            for (count = 0; count < 10; ++count) {
                play_random_noise(rand() % 10 + 20, 5, 300);
                play_random_noise(10000, 3000, 300);
                play_random_noise(5000, 500, 300);
            }
            play_random_noise(10000, 5000, 9000);
            break;

        case 2:
            for (count = 0; count < 4; ++count) {
                play_random_noise(20, 1, 300);
                play_random_noise(rand() % 10 + 20, 5, 3000);
            }
            break;

        case 3:
            for (count = 0; count < 6; ++count) {
                play_random_noise(rand() % 10 + 20, 5, 300);
                play_random_noise(10000, 3000, 300);
                play_random_noise(5000, 500, 300);
            }
            break;

        case 4:
            for (count = 0; count < 150; ++count) {
                sound(rand() % 7000 + 6000);
                delay(1);
            }
            break;

        case 5:
            play_random_noise(300, 200, 60);
            play_alternating_tones(20, 50, 50, 3);
            break;

        case 6:
            for (count = 1000; count < 14000; count = count + 2000)
                play_alternating_tones(count, count + 1000, 2, 10);
            break;

        case 7:
            play_alternating_tones(2000, 5000, 50, 2);
            play_alternating_tones(6000, 9000, 50, 4);
            play_tone_sweep(6000, 7000, 5, 40);
            play_random_noise(7000, 250, 18000);
            break;

        case 8:
            play_tone_sweep(500, 1000, 10, 100);
            play_tone_sweep(1000, 1200, 20, 50);
            break;

        case 9:
            play_random_noise(500, 200, 120);
            play_random_noise(200, 100, 180);
            play_random_noise(100, 50, 300);
            delay(50);
            for (count = 0; count < 100; ++count) {
                sound(rand() % 8000 + 2000);
                delay(1);
            }
            nosound();
            delay(20);
            for (count = 0; count < 100; ++count) {
                sound(rand() % 4000 + 200);
                delay(1);
            }
            break;

        case 10:
            play_random_noise(10000, 3000, 30000);
            break;

        case 11:
            for (count = 0; count < 2400 / sound_speed_divisor; ++count) {
                sound(rand() % 31000 + 21);
                delay(1);
            }
            break;

        case 12:
            for (count = 0; count < 24000 / sound_speed_divisor; ++count)
                sound(rand() % 31000 + 21);
            break;

        case 13:
            play_alternating_tones(9500, 10000, 10, 35);
            play_alternating_tones(9000, 9500, 10, 35);
            break;

        case 14:
            play_random_noise(500, 200, 120);
            delay(40);
            play_random_noise(200, 100, 180);
            delay(40);
            play_random_noise(100, 50, 300);
            delay(40);
            play_random_noise(100, 50, 300);
            delay(40);
            for (count = 0; count < 8; ++count) {
                play_random_noise(20, 1, 300);
                play_random_noise(rand() % 10 + 20, 5, 3000);
            }
            for (count = 0; count < 30000 / sound_speed_divisor; ++count)
                sound(rand() % 31000 + 21);
            play_random_noise(9000, 4000, 15000);
            break;

        case 15:
            for (count = 0; count < 2; ++count) {
                play_random_noise(20, 1, 300);
                play_random_noise(rand() % 10 + 20, 5, 3000);
            }
            for (count = 1000; count < 14000; count = count + 2000)
                play_alternating_tones(count, count + 1000, 2, 10);
            break;

        case 16:
            play_tone_sweep(60, 100, 10, 10);
            delay(20);
            play_tone_sweep(60, 200, 10, 10);
            delay(20);
            play_tone_sweep(60, 300, 10, 10);
            break;

        case 17:
            play_random_noise(500, 500, 3600);
            nosound();
            delay(110);
            play_random_noise(500, 500, 3600);
            nosound();
            delay(110);
            play_random_noise(500, 500, 3600);
            break;

        case 18:
            play_random_noise(40, 4, 42000);
            play_random_noise(100, 4, 42000);
            play_random_noise(40, 4, 30000);
            play_random_noise(40, 4, 30000);
            play_random_noise(40, 4, 30000);
            if (bioskey(1))
                break;
            play_random_noise(100, 4, 30000);
            play_random_noise(100, 4, 30000);
            play_random_noise(100, 4, 30000);
            if (bioskey(1))
                break;
            play_random_noise(40, 4, 30000);
            play_random_noise(40, 4, 30000);
            play_random_noise(40, 4, 30000);
            break;

        case 19:
            for (count = 0; count < 15; ++count) {
                play_random_noise(5800, 3000, 1500);
                play_random_noise(6400, 2000, 1500);
            }
            break;

        case 20:
            play_random_noise(130, 4, 42000);
            nosound();
            delay(50);
            play_random_noise(130, 4, 30000);
            play_random_noise(174, 4, 60000);
            play_random_noise(174, 4, 60000);
            play_random_noise(174, 4, 60000);
            if (bioskey(1))
                break;

            play_random_noise(130, 4, 42000);
            nosound();
            delay(50);
            play_random_noise(174, 4, 30000);
            play_random_noise(220, 4, 60000);
            play_random_noise(220, 4, 60000);
            play_random_noise(220, 4, 60000);
            if (bioskey(1))
                break;

            play_random_noise(130, 4, 42000);
            nosound();
            delay(50);
            play_random_noise(174, 4, 30000);
            play_random_noise(220, 4, 36000);
            play_random_noise(220, 4, 36000);
            if (bioskey(1))
                break;

            play_random_noise(130, 4, 42000);
            nosound();
            delay(50);
            play_random_noise(174, 4, 30000);
            play_random_noise(220, 4, 36000);
            play_random_noise(220, 4, 36000);
            if (bioskey(1))
                break;

            play_random_noise(130, 4, 42000);
            nosound();
            delay(50);
            play_random_noise(174, 4, 30000);
            play_random_noise(220, 4, 60000);
            play_random_noise(220, 4, 60000);
            play_random_noise(220, 4, 60000);
            break;
    }

    nosound();
    return 0;
}
