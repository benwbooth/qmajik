/* PC-speaker sound-effect dispatcher recovered from MAJIK.EXE. */

int sound_enabled;
char unused_sound_state[2];
unsigned int sound_speed_divisor;

extern int play_random_noise();
extern int play_frequency_sweep();
extern int play_two_tone();
extern int raw_random(void);
extern int start_sound_tone(int frequency);
extern int stop_sound_tone(void);
extern int sound_delay(int ticks);
extern int sound_key_pressed(int mode);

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
            sound_delay(40);
            play_random_noise(500, 200, 120);
            play_random_noise(200, 100, 180);
            play_random_noise(100, 50, 300);
            break;

        case 1:
            for (count = 0; count < 10; ++count) {
                play_random_noise(raw_random() % 10 + 20, 5, 300);
                play_random_noise(10000, 3000, 300);
                play_random_noise(5000, 500, 300);
            }
            play_random_noise(10000, 5000, 9000);
            break;

        case 2:
            for (count = 0; count < 4; ++count) {
                play_random_noise(20, 1, 300);
                play_random_noise(raw_random() % 10 + 20, 5, 3000);
            }
            break;

        case 3:
            for (count = 0; count < 6; ++count) {
                play_random_noise(raw_random() % 10 + 20, 5, 300);
                play_random_noise(10000, 3000, 300);
                play_random_noise(5000, 500, 300);
            }
            break;

        case 4:
            for (count = 0; count < 150; ++count) {
                start_sound_tone(raw_random() % 7000 + 6000);
                sound_delay(1);
            }
            break;

        case 5:
            play_random_noise(300, 200, 60);
            play_two_tone(20, 50, 50, 3);
            break;

        case 6:
            for (count = 1000; count < 14000; count = count + 2000)
                play_two_tone(count, count + 1000, 2, 10);
            break;

        case 7:
            play_two_tone(2000, 5000, 50, 2);
            play_two_tone(6000, 9000, 50, 4);
            play_frequency_sweep(6000, 7000, 5, 40);
            play_random_noise(7000, 250, 18000);
            break;

        case 8:
            play_frequency_sweep(500, 1000, 10, 100);
            play_frequency_sweep(1000, 1200, 20, 50);
            break;

        case 9:
            play_random_noise(500, 200, 120);
            play_random_noise(200, 100, 180);
            play_random_noise(100, 50, 300);
            sound_delay(50);
            for (count = 0; count < 100; ++count) {
                start_sound_tone(raw_random() % 8000 + 2000);
                sound_delay(1);
            }
            stop_sound_tone();
            sound_delay(20);
            for (count = 0; count < 100; ++count) {
                start_sound_tone(raw_random() % 4000 + 200);
                sound_delay(1);
            }
            break;

        case 10:
            play_random_noise(10000, 3000, 30000);
            break;

        case 11:
            for (count = 0; count < 2400 / sound_speed_divisor; ++count) {
                start_sound_tone(raw_random() % 31000 + 21);
                sound_delay(1);
            }
            break;

        case 12:
            for (count = 0; count < 24000 / sound_speed_divisor; ++count)
                start_sound_tone(raw_random() % 31000 + 21);
            break;

        case 13:
            play_two_tone(9500, 10000, 10, 35);
            play_two_tone(9000, 9500, 10, 35);
            break;

        case 14:
            play_random_noise(500, 200, 120);
            sound_delay(40);
            play_random_noise(200, 100, 180);
            sound_delay(40);
            play_random_noise(100, 50, 300);
            sound_delay(40);
            play_random_noise(100, 50, 300);
            sound_delay(40);
            for (count = 0; count < 8; ++count) {
                play_random_noise(20, 1, 300);
                play_random_noise(raw_random() % 10 + 20, 5, 3000);
            }
            for (count = 0; count < 30000 / sound_speed_divisor; ++count)
                start_sound_tone(raw_random() % 31000 + 21);
            play_random_noise(9000, 4000, 15000);
            break;

        case 15:
            for (count = 0; count < 2; ++count) {
                play_random_noise(20, 1, 300);
                play_random_noise(raw_random() % 10 + 20, 5, 3000);
            }
            for (count = 1000; count < 14000; count = count + 2000)
                play_two_tone(count, count + 1000, 2, 10);
            break;

        case 16:
            play_frequency_sweep(60, 100, 10, 10);
            sound_delay(20);
            play_frequency_sweep(60, 200, 10, 10);
            sound_delay(20);
            play_frequency_sweep(60, 300, 10, 10);
            break;

        case 17:
            play_random_noise(500, 500, 3600);
            stop_sound_tone();
            sound_delay(110);
            play_random_noise(500, 500, 3600);
            stop_sound_tone();
            sound_delay(110);
            play_random_noise(500, 500, 3600);
            break;

        case 18:
            play_random_noise(40, 4, 42000);
            play_random_noise(100, 4, 42000);
            play_random_noise(40, 4, 30000);
            play_random_noise(40, 4, 30000);
            play_random_noise(40, 4, 30000);
            if (sound_key_pressed(1))
                break;
            play_random_noise(100, 4, 30000);
            play_random_noise(100, 4, 30000);
            play_random_noise(100, 4, 30000);
            if (sound_key_pressed(1))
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
            stop_sound_tone();
            sound_delay(50);
            play_random_noise(130, 4, 30000);
            play_random_noise(174, 4, 60000);
            play_random_noise(174, 4, 60000);
            play_random_noise(174, 4, 60000);
            if (sound_key_pressed(1))
                break;

            play_random_noise(130, 4, 42000);
            stop_sound_tone();
            sound_delay(50);
            play_random_noise(174, 4, 30000);
            play_random_noise(220, 4, 60000);
            play_random_noise(220, 4, 60000);
            play_random_noise(220, 4, 60000);
            if (sound_key_pressed(1))
                break;

            play_random_noise(130, 4, 42000);
            stop_sound_tone();
            sound_delay(50);
            play_random_noise(174, 4, 30000);
            play_random_noise(220, 4, 36000);
            play_random_noise(220, 4, 36000);
            if (sound_key_pressed(1))
                break;

            play_random_noise(130, 4, 42000);
            stop_sound_tone();
            sound_delay(50);
            play_random_noise(174, 4, 30000);
            play_random_noise(220, 4, 36000);
            play_random_noise(220, 4, 36000);
            if (sound_key_pressed(1))
                break;

            play_random_noise(130, 4, 42000);
            stop_sound_tone();
            sound_delay(50);
            play_random_noise(174, 4, 30000);
            play_random_noise(220, 4, 60000);
            play_random_noise(220, 4, 60000);
            play_random_noise(220, 4, 60000);
            break;
    }

    stop_sound_tone();
    return 0;
}
