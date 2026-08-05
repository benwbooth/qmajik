#include "qapi.h"
#include "qconst.h"
/* PC-speaker sound-effect dispatcher recovered from MAJIK.EXE. */

enum sound_sequence_rule {
    SOUND_OPTION_GAP_BYTES = 2,
    SOUND_DESCENDING_PAUSE = 40,
    SOUND_LAYERED_CRASH_REPETITIONS = 10,
    SOUND_REPEATED_CRASH_REPETITIONS = 6,
    SOUND_SHORT_CRACKLE_REPETITIONS = 4,
    SOUND_LONG_CRACKLE_REPETITIONS = 8,
    SOUND_RISING_CRACKLE_REPETITIONS = 2,
    SOUND_HIGH_HISS_SAMPLES = 150,
    SOUND_RANDOM_PULSE_SAMPLES = 100,
    SOUND_REPEATED_PAIR_COUNT = 15,
    SOUND_BIOS_KEY_READY = 1,
    SOUND_ONE_TICK_DELAY = 1,
    SOUND_PULSE_PAUSE = 50,
    SOUND_SHORT_PULSE_PAUSE = 20,
    SOUND_TRIPLE_PULSE_PAUSE = 110,
    SOUND_RANDOM_CRACKLE_RANGE = 10,
    SOUND_RANDOM_CRACKLE_BASE = 20,
    SOUND_HIGH_HISS_RANGE = 7000,
    SOUND_HIGH_HISS_BASE = 6000,
    SOUND_FIRST_PULSE_RANGE = 8000,
    SOUND_FIRST_PULSE_BASE = 2000,
    SOUND_SECOND_PULSE_RANGE = 4000,
    SOUND_SECOND_PULSE_BASE = 200,
    SOUND_WIDE_HISS_RANGE = 31000,
    SOUND_WIDE_HISS_BASE = 21,
    SOUND_TIMED_HISS_SAMPLES = 2400,
    SOUND_CONTINUOUS_HISS_SAMPLES = 24000,
    SOUND_DESCENDING_HISS_SAMPLES = 30000,
    SOUND_RISE_START_FREQUENCY = 1000,
    SOUND_RISE_END_FREQUENCY = 14000,
    SOUND_RISE_FREQUENCY_STEP = 2000,
    SOUND_RISE_SECOND_TONE_OFFSET = 1000
};

enum sound_noise_burst {
    SOUND_DESCENT_HIGH_BASE = 500,
    SOUND_DESCENT_HIGH_WIDTH = 200,
    SOUND_DESCENT_HIGH_DURATION = 120,
    SOUND_DESCENT_MIDDLE_BASE = 200,
    SOUND_DESCENT_MIDDLE_WIDTH = 100,
    SOUND_DESCENT_MIDDLE_DURATION = 180,
    SOUND_DESCENT_LOW_BASE = 100,
    SOUND_DESCENT_LOW_WIDTH = 50,
    SOUND_DESCENT_LOW_DURATION = 300,
    SOUND_CRACKLE_BASE = 20,
    SOUND_CRACKLE_WIDTH = 1,
    SOUND_CRACKLE_DURATION = 300,
    SOUND_LONG_CRACKLE_WIDTH = 5,
    SOUND_LONG_CRACKLE_DURATION = 3000,
    SOUND_CRASH_HIGH_BASE = 10000,
    SOUND_CRASH_HIGH_WIDTH = 3000,
    SOUND_CRASH_MIDDLE_BASE = 5000,
    SOUND_CRASH_MIDDLE_WIDTH = 500,
    SOUND_CRASH_LAYER_DURATION = 300,
    SOUND_CRASH_TAIL_WIDTH = 5000,
    SOUND_CRASH_TAIL_DURATION = 9000,
    SOUND_ALTERNATING_NOISE_BASE = 300,
    SOUND_ALTERNATING_NOISE_WIDTH = 200,
    SOUND_ALTERNATING_NOISE_DURATION = 60,
    SOUND_COMPLEX_NOISE_BASE = 7000,
    SOUND_COMPLEX_NOISE_WIDTH = 250,
    SOUND_COMPLEX_NOISE_DURATION = 18000,
    SOUND_LONG_NOISE_DURATION = 30000,
    SOUND_DESCENDING_CRASH_BASE = 9000,
    SOUND_DESCENDING_CRASH_WIDTH = 4000,
    SOUND_DESCENDING_CRASH_DURATION = 15000,
    SOUND_TRIPLE_PULSE_BASE = 500,
    SOUND_TRIPLE_PULSE_WIDTH = 500,
    SOUND_TRIPLE_PULSE_DURATION = 3600,
    SOUND_PATTERN_LOW_BASE = 40,
    SOUND_PATTERN_MIDDLE_BASE = 100,
    SOUND_PATTERN_WIDTH = 4,
    SOUND_PATTERN_DURATION = 30000,
    SOUND_PAIR_FIRST_BASE = 5800,
    SOUND_PAIR_FIRST_WIDTH = 3000,
    SOUND_PAIR_SECOND_BASE = 6400,
    SOUND_PAIR_SECOND_WIDTH = 2000,
    SOUND_PAIR_DURATION = 1500,
    SOUND_PATTERN_C_BASE = 130,
    SOUND_PATTERN_F_BASE = 174,
    SOUND_PATTERN_A_BASE = 220
};

enum sound_tone_rule {
    SOUND_ALTERNATING_LOW_FREQUENCY = 20,
    SOUND_ALTERNATING_HIGH_FREQUENCY = 50,
    SOUND_ALTERNATING_DELAY = 50,
    SOUND_ALTERNATING_REPETITIONS = 3,
    SOUND_RISE_TONE_DELAY = 2,
    SOUND_RISE_TONE_REPETITIONS = 10,
    SOUND_COMPLEX_FIRST_LOW = 2000,
    SOUND_COMPLEX_FIRST_HIGH = 5000,
    SOUND_COMPLEX_FIRST_DELAY = 50,
    SOUND_COMPLEX_FIRST_REPETITIONS = 2,
    SOUND_COMPLEX_SECOND_LOW = 6000,
    SOUND_COMPLEX_SECOND_HIGH = 9000,
    SOUND_COMPLEX_SECOND_REPETITIONS = 4,
    SOUND_COMPLEX_SWEEP_END = 7000,
    SOUND_COMPLEX_SWEEP_DELAY = 5,
    SOUND_COMPLEX_SWEEP_STEP = 40,
    SOUND_DOUBLE_SWEEP_FIRST_START = 500,
    SOUND_DOUBLE_SWEEP_FIRST_END = 1000,
    SOUND_DOUBLE_SWEEP_FIRST_DELAY = 10,
    SOUND_DOUBLE_SWEEP_FIRST_STEP = 100,
    SOUND_DOUBLE_SWEEP_SECOND_END = 1200,
    SOUND_DOUBLE_SWEEP_SECOND_DELAY = 20,
    SOUND_DOUBLE_SWEEP_SECOND_STEP = 50,
    SOUND_PAIR_DESCENT_HIGH_LOW = 9500,
    SOUND_PAIR_DESCENT_HIGH_HIGH = 10000,
    SOUND_PAIR_DESCENT_LOW_LOW = 9000,
    SOUND_PAIR_DESCENT_DELAY = 10,
    SOUND_PAIR_DESCENT_REPETITIONS = 35,
    SOUND_TRIPLE_SWEEP_START = 60,
    SOUND_TRIPLE_SWEEP_FIRST_END = 100,
    SOUND_TRIPLE_SWEEP_SECOND_END = 200,
    SOUND_TRIPLE_SWEEP_THIRD_END = 300,
    SOUND_TRIPLE_SWEEP_DELAY = 10,
    SOUND_TRIPLE_SWEEP_STEP = 10
};

/* These durations exceed Turbo C's 16-bit int/enum range.  Keeping the
   unsuffixed decimal spelling preserves the original long argument type. */
#define SOUND_PATTERN_OPENING_DURATION 42000
#define SOUND_PATTERN_MIDDLE_DURATION 36000
#define SOUND_PATTERN_LONG_DURATION 60000

#ifdef QMAJIK_TEXT_TRANSLATION_UNIT
extern int near option_sound_enabled;
extern unsigned int near machine_pace;
#define sound_enabled option_sound_enabled
#define sound_speed_divisor machine_pace
#else
int sound_enabled;
/* Stands in for the pictures-option word that separates the sound
   switch from the speed divisor in the umbrella TU's data layout. */
char pictures_option_storage[SOUND_OPTION_GAP_BYTES];
unsigned int sound_speed_divisor;
#endif

#ifndef __clang__
extern int play_random_noise();
#endif
#ifndef __clang__
extern int play_tone_sweep();
#endif
#ifndef __clang__
extern int play_alternating_tones();
#endif
#ifndef __clang__
extern int rand(void);
#endif
#ifndef __clang__
extern void sound(qmajik_speaker_frequency frequency);
#endif
#ifndef __clang__
extern void nosound(void);
#endif
#ifndef __clang__
extern void delay(qmajik_tone_delay ticks);
#endif
#ifndef __clang__
extern int bioskey(int mode);
#endif

/*
 * Play PC-speaker effect 0..20, each built from random-noise bursts
 * (play_random_noise), tone sweeps, and alternating tones.  Effects
 * 11, 12, and 14 divide their length by the machine-speed class;
 * 18 and 20 poll the keyboard so a keypress cuts them short.
 */
int play_sound_effect(qmajik_sound_effect effect)
{
    register unsigned int sequence_step;

    if (sound_enabled == 0)
        return 0;

    switch (effect) {
        case QMAJIK_SOUND_BURST_DESCENDING:
            play_random_noise(SOUND_DESCENT_HIGH_BASE,
                              SOUND_DESCENT_HIGH_WIDTH,
                              SOUND_DESCENT_HIGH_DURATION);
            play_random_noise(SOUND_DESCENT_MIDDLE_BASE,
                              SOUND_DESCENT_MIDDLE_WIDTH,
                              SOUND_DESCENT_MIDDLE_DURATION);
            play_random_noise(SOUND_DESCENT_LOW_BASE,
                              SOUND_DESCENT_LOW_WIDTH,
                              SOUND_DESCENT_LOW_DURATION);
            delay(SOUND_DESCENDING_PAUSE);
            play_random_noise(SOUND_DESCENT_HIGH_BASE,
                              SOUND_DESCENT_HIGH_WIDTH,
                              SOUND_DESCENT_HIGH_DURATION);
            play_random_noise(SOUND_DESCENT_MIDDLE_BASE,
                              SOUND_DESCENT_MIDDLE_WIDTH,
                              SOUND_DESCENT_MIDDLE_DURATION);
            play_random_noise(SOUND_DESCENT_LOW_BASE,
                              SOUND_DESCENT_LOW_WIDTH,
                              SOUND_DESCENT_LOW_DURATION);
            break;

        case QMAJIK_SOUND_CRASH_LAYERED:
            for (sequence_step = 0;
                 sequence_step < SOUND_LAYERED_CRASH_REPETITIONS;
                 ++sequence_step) {
                play_random_noise(rand() % SOUND_RANDOM_CRACKLE_RANGE +
                                      SOUND_RANDOM_CRACKLE_BASE,
                                  SOUND_LONG_CRACKLE_WIDTH,
                                  SOUND_CRACKLE_DURATION);
                play_random_noise(SOUND_CRASH_HIGH_BASE,
                                  SOUND_CRASH_HIGH_WIDTH,
                                  SOUND_CRASH_LAYER_DURATION);
                play_random_noise(SOUND_CRASH_MIDDLE_BASE,
                                  SOUND_CRASH_MIDDLE_WIDTH,
                                  SOUND_CRASH_LAYER_DURATION);
            }
            play_random_noise(SOUND_CRASH_HIGH_BASE,
                              SOUND_CRASH_TAIL_WIDTH,
                              SOUND_CRASH_TAIL_DURATION);
            break;

        case QMAJIK_SOUND_CRACKLE_SHORT:
            for (sequence_step = 0;
                 sequence_step < SOUND_SHORT_CRACKLE_REPETITIONS;
                 ++sequence_step) {
                play_random_noise(SOUND_CRACKLE_BASE,
                                  SOUND_CRACKLE_WIDTH,
                                  SOUND_CRACKLE_DURATION);
                play_random_noise(rand() % SOUND_RANDOM_CRACKLE_RANGE +
                                      SOUND_RANDOM_CRACKLE_BASE,
                                  SOUND_LONG_CRACKLE_WIDTH,
                                  SOUND_LONG_CRACKLE_DURATION);
            }
            break;

        case QMAJIK_SOUND_CRASH_REPEATED:
            for (sequence_step = 0;
                 sequence_step < SOUND_REPEATED_CRASH_REPETITIONS;
                 ++sequence_step) {
                play_random_noise(rand() % SOUND_RANDOM_CRACKLE_RANGE +
                                      SOUND_RANDOM_CRACKLE_BASE,
                                  SOUND_LONG_CRACKLE_WIDTH,
                                  SOUND_CRACKLE_DURATION);
                play_random_noise(SOUND_CRASH_HIGH_BASE,
                                  SOUND_CRASH_HIGH_WIDTH,
                                  SOUND_CRASH_LAYER_DURATION);
                play_random_noise(SOUND_CRASH_MIDDLE_BASE,
                                  SOUND_CRASH_MIDDLE_WIDTH,
                                  SOUND_CRASH_LAYER_DURATION);
            }
            break;

        case QMAJIK_SOUND_HISS_HIGH_RANDOM:
            for (sequence_step = 0;
                 sequence_step < SOUND_HIGH_HISS_SAMPLES;
                 ++sequence_step) {
                sound(rand() % SOUND_HIGH_HISS_RANGE + SOUND_HIGH_HISS_BASE);
                delay(SOUND_ONE_TICK_DELAY);
            }
            break;

        case QMAJIK_SOUND_ALTERNATING_NOISE:
            play_random_noise(SOUND_ALTERNATING_NOISE_BASE,
                              SOUND_ALTERNATING_NOISE_WIDTH,
                              SOUND_ALTERNATING_NOISE_DURATION);
            play_alternating_tones(SOUND_ALTERNATING_LOW_FREQUENCY,
                                   SOUND_ALTERNATING_HIGH_FREQUENCY,
                                   SOUND_ALTERNATING_DELAY,
                                   SOUND_ALTERNATING_REPETITIONS);
            break;

        case QMAJIK_SOUND_ALTERNATING_RISE:
            for (sequence_step = SOUND_RISE_START_FREQUENCY;
                 sequence_step < SOUND_RISE_END_FREQUENCY;
                 sequence_step = sequence_step + SOUND_RISE_FREQUENCY_STEP)
                play_alternating_tones(
                    sequence_step,
                    sequence_step + SOUND_RISE_SECOND_TONE_OFFSET,
                    SOUND_RISE_TONE_DELAY, SOUND_RISE_TONE_REPETITIONS);
            break;

        case QMAJIK_SOUND_RISING_COMPLEX:
            play_alternating_tones(SOUND_COMPLEX_FIRST_LOW,
                                   SOUND_COMPLEX_FIRST_HIGH,
                                   SOUND_COMPLEX_FIRST_DELAY,
                                   SOUND_COMPLEX_FIRST_REPETITIONS);
            play_alternating_tones(SOUND_COMPLEX_SECOND_LOW,
                                   SOUND_COMPLEX_SECOND_HIGH,
                                   SOUND_COMPLEX_FIRST_DELAY,
                                   SOUND_COMPLEX_SECOND_REPETITIONS);
            play_tone_sweep(SOUND_COMPLEX_SECOND_LOW,
                            SOUND_COMPLEX_SWEEP_END,
                            SOUND_COMPLEX_SWEEP_DELAY,
                            SOUND_COMPLEX_SWEEP_STEP);
            play_random_noise(SOUND_COMPLEX_NOISE_BASE,
                              SOUND_COMPLEX_NOISE_WIDTH,
                              SOUND_COMPLEX_NOISE_DURATION);
            break;

        case QMAJIK_SOUND_SWEEP_DOUBLE:
            play_tone_sweep(SOUND_DOUBLE_SWEEP_FIRST_START,
                            SOUND_DOUBLE_SWEEP_FIRST_END,
                            SOUND_DOUBLE_SWEEP_FIRST_DELAY,
                            SOUND_DOUBLE_SWEEP_FIRST_STEP);
            play_tone_sweep(SOUND_DOUBLE_SWEEP_FIRST_END,
                            SOUND_DOUBLE_SWEEP_SECOND_END,
                            SOUND_DOUBLE_SWEEP_SECOND_DELAY,
                            SOUND_DOUBLE_SWEEP_SECOND_STEP);
            break;

        case QMAJIK_SOUND_PULSES_RANDOM:
            play_random_noise(SOUND_DESCENT_HIGH_BASE,
                              SOUND_DESCENT_HIGH_WIDTH,
                              SOUND_DESCENT_HIGH_DURATION);
            play_random_noise(SOUND_DESCENT_MIDDLE_BASE,
                              SOUND_DESCENT_MIDDLE_WIDTH,
                              SOUND_DESCENT_MIDDLE_DURATION);
            play_random_noise(SOUND_DESCENT_LOW_BASE,
                              SOUND_DESCENT_LOW_WIDTH,
                              SOUND_DESCENT_LOW_DURATION);
            delay(SOUND_PULSE_PAUSE);
            for (sequence_step = 0;
                 sequence_step < SOUND_RANDOM_PULSE_SAMPLES;
                 ++sequence_step) {
                sound(rand() % SOUND_FIRST_PULSE_RANGE +
                      SOUND_FIRST_PULSE_BASE);
                delay(SOUND_ONE_TICK_DELAY);
            }
            nosound();
            delay(SOUND_SHORT_PULSE_PAUSE);
            for (sequence_step = 0;
                 sequence_step < SOUND_RANDOM_PULSE_SAMPLES;
                 ++sequence_step) {
                sound(rand() % SOUND_SECOND_PULSE_RANGE +
                      SOUND_SECOND_PULSE_BASE);
                delay(SOUND_ONE_TICK_DELAY);
            }
            break;

        case QMAJIK_SOUND_NOISE_LONG:
            play_random_noise(SOUND_CRASH_HIGH_BASE,
                              SOUND_CRASH_HIGH_WIDTH,
                              SOUND_LONG_NOISE_DURATION);
            break;

        case QMAJIK_SOUND_HISS_TIMED:
            for (sequence_step = 0;
                 sequence_step <
                     SOUND_TIMED_HISS_SAMPLES / sound_speed_divisor;
                 ++sequence_step) {
                sound(rand() % SOUND_WIDE_HISS_RANGE + SOUND_WIDE_HISS_BASE);
                delay(SOUND_ONE_TICK_DELAY);
            }
            break;

        case QMAJIK_SOUND_HISS_CONTINUOUS:
            for (sequence_step = 0;
                 sequence_step <
                     SOUND_CONTINUOUS_HISS_SAMPLES / sound_speed_divisor;
                 ++sequence_step)
                sound(rand() % SOUND_WIDE_HISS_RANGE + SOUND_WIDE_HISS_BASE);
            break;

        case QMAJIK_SOUND_PAIRS_DESCENDING:
            play_alternating_tones(SOUND_PAIR_DESCENT_HIGH_LOW,
                                   SOUND_PAIR_DESCENT_HIGH_HIGH,
                                   SOUND_PAIR_DESCENT_DELAY,
                                   SOUND_PAIR_DESCENT_REPETITIONS);
            play_alternating_tones(SOUND_PAIR_DESCENT_LOW_LOW,
                                   SOUND_PAIR_DESCENT_HIGH_LOW,
                                   SOUND_PAIR_DESCENT_DELAY,
                                   SOUND_PAIR_DESCENT_REPETITIONS);
            break;

        case QMAJIK_SOUND_CRACKLE_DESCENDING:
            play_random_noise(SOUND_DESCENT_HIGH_BASE,
                              SOUND_DESCENT_HIGH_WIDTH,
                              SOUND_DESCENT_HIGH_DURATION);
            delay(SOUND_DESCENDING_PAUSE);
            play_random_noise(SOUND_DESCENT_MIDDLE_BASE,
                              SOUND_DESCENT_MIDDLE_WIDTH,
                              SOUND_DESCENT_MIDDLE_DURATION);
            delay(SOUND_DESCENDING_PAUSE);
            play_random_noise(SOUND_DESCENT_LOW_BASE,
                              SOUND_DESCENT_LOW_WIDTH,
                              SOUND_DESCENT_LOW_DURATION);
            delay(SOUND_DESCENDING_PAUSE);
            play_random_noise(SOUND_DESCENT_LOW_BASE,
                              SOUND_DESCENT_LOW_WIDTH,
                              SOUND_DESCENT_LOW_DURATION);
            delay(SOUND_DESCENDING_PAUSE);
            for (sequence_step = 0;
                 sequence_step < SOUND_LONG_CRACKLE_REPETITIONS;
                 ++sequence_step) {
                play_random_noise(SOUND_CRACKLE_BASE,
                                  SOUND_CRACKLE_WIDTH,
                                  SOUND_CRACKLE_DURATION);
                play_random_noise(rand() % SOUND_RANDOM_CRACKLE_RANGE +
                                      SOUND_RANDOM_CRACKLE_BASE,
                                  SOUND_LONG_CRACKLE_WIDTH,
                                  SOUND_LONG_CRACKLE_DURATION);
            }
            for (sequence_step = 0;
                 sequence_step <
                     SOUND_DESCENDING_HISS_SAMPLES / sound_speed_divisor;
                 ++sequence_step)
                sound(rand() % SOUND_WIDE_HISS_RANGE + SOUND_WIDE_HISS_BASE);
            play_random_noise(SOUND_DESCENDING_CRASH_BASE,
                              SOUND_DESCENDING_CRASH_WIDTH,
                              SOUND_DESCENDING_CRASH_DURATION);
            break;

        case QMAJIK_SOUND_CRACKLE_RISING:
            for (sequence_step = 0;
                 sequence_step < SOUND_RISING_CRACKLE_REPETITIONS;
                 ++sequence_step) {
                play_random_noise(SOUND_CRACKLE_BASE,
                                  SOUND_CRACKLE_WIDTH,
                                  SOUND_CRACKLE_DURATION);
                play_random_noise(rand() % SOUND_RANDOM_CRACKLE_RANGE +
                                      SOUND_RANDOM_CRACKLE_BASE,
                                  SOUND_LONG_CRACKLE_WIDTH,
                                  SOUND_LONG_CRACKLE_DURATION);
            }
            for (sequence_step = SOUND_RISE_START_FREQUENCY;
                 sequence_step < SOUND_RISE_END_FREQUENCY;
                 sequence_step = sequence_step + SOUND_RISE_FREQUENCY_STEP)
                play_alternating_tones(
                    sequence_step,
                    sequence_step + SOUND_RISE_SECOND_TONE_OFFSET,
                    SOUND_RISE_TONE_DELAY, SOUND_RISE_TONE_REPETITIONS);
            break;

        case QMAJIK_SOUND_SWEEPS_THREE:
            play_tone_sweep(SOUND_TRIPLE_SWEEP_START,
                            SOUND_TRIPLE_SWEEP_FIRST_END,
                            SOUND_TRIPLE_SWEEP_DELAY,
                            SOUND_TRIPLE_SWEEP_STEP);
            delay(SOUND_SHORT_PULSE_PAUSE);
            play_tone_sweep(SOUND_TRIPLE_SWEEP_START,
                            SOUND_TRIPLE_SWEEP_SECOND_END,
                            SOUND_TRIPLE_SWEEP_DELAY,
                            SOUND_TRIPLE_SWEEP_STEP);
            delay(SOUND_SHORT_PULSE_PAUSE);
            play_tone_sweep(SOUND_TRIPLE_SWEEP_START,
                            SOUND_TRIPLE_SWEEP_THIRD_END,
                            SOUND_TRIPLE_SWEEP_DELAY,
                            SOUND_TRIPLE_SWEEP_STEP);
            break;

        case QMAJIK_SOUND_PULSES_THREE:
            play_random_noise(SOUND_TRIPLE_PULSE_BASE,
                              SOUND_TRIPLE_PULSE_WIDTH,
                              SOUND_TRIPLE_PULSE_DURATION);
            nosound();
            delay(SOUND_TRIPLE_PULSE_PAUSE);
            play_random_noise(SOUND_TRIPLE_PULSE_BASE,
                              SOUND_TRIPLE_PULSE_WIDTH,
                              SOUND_TRIPLE_PULSE_DURATION);
            nosound();
            delay(SOUND_TRIPLE_PULSE_PAUSE);
            play_random_noise(SOUND_TRIPLE_PULSE_BASE,
                              SOUND_TRIPLE_PULSE_WIDTH,
                              SOUND_TRIPLE_PULSE_DURATION);
            break;

        case QMAJIK_SOUND_PATTERN_NOISE:
            play_random_noise(SOUND_PATTERN_LOW_BASE,
                              SOUND_PATTERN_WIDTH,
                              SOUND_PATTERN_OPENING_DURATION);
            play_random_noise(SOUND_PATTERN_MIDDLE_BASE,
                              SOUND_PATTERN_WIDTH,
                              SOUND_PATTERN_OPENING_DURATION);
            play_random_noise(SOUND_PATTERN_LOW_BASE,
                              SOUND_PATTERN_WIDTH,
                              SOUND_PATTERN_DURATION);
            play_random_noise(SOUND_PATTERN_LOW_BASE,
                              SOUND_PATTERN_WIDTH,
                              SOUND_PATTERN_DURATION);
            play_random_noise(SOUND_PATTERN_LOW_BASE,
                              SOUND_PATTERN_WIDTH,
                              SOUND_PATTERN_DURATION);
            if (bioskey(SOUND_BIOS_KEY_READY))
                break;
            play_random_noise(SOUND_PATTERN_MIDDLE_BASE,
                              SOUND_PATTERN_WIDTH,
                              SOUND_PATTERN_DURATION);
            play_random_noise(SOUND_PATTERN_MIDDLE_BASE,
                              SOUND_PATTERN_WIDTH,
                              SOUND_PATTERN_DURATION);
            play_random_noise(SOUND_PATTERN_MIDDLE_BASE,
                              SOUND_PATTERN_WIDTH,
                              SOUND_PATTERN_DURATION);
            if (bioskey(SOUND_BIOS_KEY_READY))
                break;
            play_random_noise(SOUND_PATTERN_LOW_BASE,
                              SOUND_PATTERN_WIDTH,
                              SOUND_PATTERN_DURATION);
            play_random_noise(SOUND_PATTERN_LOW_BASE,
                              SOUND_PATTERN_WIDTH,
                              SOUND_PATTERN_DURATION);
            play_random_noise(SOUND_PATTERN_LOW_BASE,
                              SOUND_PATTERN_WIDTH,
                              SOUND_PATTERN_DURATION);
            break;

        case QMAJIK_SOUND_PAIRS_REPEATED:
            for (sequence_step = 0;
                 sequence_step < SOUND_REPEATED_PAIR_COUNT;
                 ++sequence_step) {
                play_random_noise(SOUND_PAIR_FIRST_BASE,
                                  SOUND_PAIR_FIRST_WIDTH,
                                  SOUND_PAIR_DURATION);
                play_random_noise(SOUND_PAIR_SECOND_BASE,
                                  SOUND_PAIR_SECOND_WIDTH,
                                  SOUND_PAIR_DURATION);
            }
            break;

        case QMAJIK_SOUND_PATTERN_TONES:
            play_random_noise(SOUND_PATTERN_C_BASE,
                              SOUND_PATTERN_WIDTH,
                              SOUND_PATTERN_OPENING_DURATION);
            nosound();
            delay(SOUND_PULSE_PAUSE);
            play_random_noise(SOUND_PATTERN_C_BASE,
                              SOUND_PATTERN_WIDTH,
                              SOUND_PATTERN_DURATION);
            play_random_noise(SOUND_PATTERN_F_BASE,
                              SOUND_PATTERN_WIDTH,
                              SOUND_PATTERN_LONG_DURATION);
            play_random_noise(SOUND_PATTERN_F_BASE,
                              SOUND_PATTERN_WIDTH,
                              SOUND_PATTERN_LONG_DURATION);
            play_random_noise(SOUND_PATTERN_F_BASE,
                              SOUND_PATTERN_WIDTH,
                              SOUND_PATTERN_LONG_DURATION);
            if (bioskey(SOUND_BIOS_KEY_READY))
                break;

            play_random_noise(SOUND_PATTERN_C_BASE,
                              SOUND_PATTERN_WIDTH,
                              SOUND_PATTERN_OPENING_DURATION);
            nosound();
            delay(SOUND_PULSE_PAUSE);
            play_random_noise(SOUND_PATTERN_F_BASE,
                              SOUND_PATTERN_WIDTH,
                              SOUND_PATTERN_DURATION);
            play_random_noise(SOUND_PATTERN_A_BASE,
                              SOUND_PATTERN_WIDTH,
                              SOUND_PATTERN_LONG_DURATION);
            play_random_noise(SOUND_PATTERN_A_BASE,
                              SOUND_PATTERN_WIDTH,
                              SOUND_PATTERN_LONG_DURATION);
            play_random_noise(SOUND_PATTERN_A_BASE,
                              SOUND_PATTERN_WIDTH,
                              SOUND_PATTERN_LONG_DURATION);
            if (bioskey(SOUND_BIOS_KEY_READY))
                break;

            play_random_noise(SOUND_PATTERN_C_BASE,
                              SOUND_PATTERN_WIDTH,
                              SOUND_PATTERN_OPENING_DURATION);
            nosound();
            delay(SOUND_PULSE_PAUSE);
            play_random_noise(SOUND_PATTERN_F_BASE,
                              SOUND_PATTERN_WIDTH,
                              SOUND_PATTERN_DURATION);
            play_random_noise(SOUND_PATTERN_A_BASE,
                              SOUND_PATTERN_WIDTH,
                              SOUND_PATTERN_MIDDLE_DURATION);
            play_random_noise(SOUND_PATTERN_A_BASE,
                              SOUND_PATTERN_WIDTH,
                              SOUND_PATTERN_MIDDLE_DURATION);
            if (bioskey(SOUND_BIOS_KEY_READY))
                break;

            play_random_noise(SOUND_PATTERN_C_BASE,
                              SOUND_PATTERN_WIDTH,
                              SOUND_PATTERN_OPENING_DURATION);
            nosound();
            delay(SOUND_PULSE_PAUSE);
            play_random_noise(SOUND_PATTERN_F_BASE,
                              SOUND_PATTERN_WIDTH,
                              SOUND_PATTERN_DURATION);
            play_random_noise(SOUND_PATTERN_A_BASE,
                              SOUND_PATTERN_WIDTH,
                              SOUND_PATTERN_MIDDLE_DURATION);
            play_random_noise(SOUND_PATTERN_A_BASE,
                              SOUND_PATTERN_WIDTH,
                              SOUND_PATTERN_MIDDLE_DURATION);
            if (bioskey(SOUND_BIOS_KEY_READY))
                break;

            play_random_noise(SOUND_PATTERN_C_BASE,
                              SOUND_PATTERN_WIDTH,
                              SOUND_PATTERN_OPENING_DURATION);
            nosound();
            delay(SOUND_PULSE_PAUSE);
            play_random_noise(SOUND_PATTERN_F_BASE,
                              SOUND_PATTERN_WIDTH,
                              SOUND_PATTERN_DURATION);
            play_random_noise(SOUND_PATTERN_A_BASE,
                              SOUND_PATTERN_WIDTH,
                              SOUND_PATTERN_LONG_DURATION);
            play_random_noise(SOUND_PATTERN_A_BASE,
                              SOUND_PATTERN_WIDTH,
                              SOUND_PATTERN_LONG_DURATION);
            play_random_noise(SOUND_PATTERN_A_BASE,
                              SOUND_PATTERN_WIDTH,
                              SOUND_PATTERN_LONG_DURATION);
            break;
    }

    nosound();
    return 0;
}
