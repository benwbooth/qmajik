#include "qconst.h"
#include "gfxdata.h"

int play_random_noise(qmajik_speaker_frequency base,
                      qmajik_noise_width width,
                      qmajik_sound_duration duration);
int play_tone_sweep(qmajik_speaker_frequency frequency,
                    qmajik_speaker_frequency end,
                    qmajik_tone_delay duration, int step);
int play_alternating_tones(qmajik_speaker_frequency first_frequency,
                           qmajik_speaker_frequency second_frequency,
                           qmajik_tone_delay duration, int repeats);
int play_sound_effect(qmajik_sound_effect effect);
int draw_packed_glyph();

extern unsigned int machine_pace;
extern int option_sound_enabled;

enum event_kind {
    EVENT_TONE = 1,
    EVENT_DELAY = 2,
    EVENT_SILENCE = 3
};

typedef struct audio_event {
    qmajik_host_int kind;
    unsigned value;
} audio_event;

static audio_event events[512];
static qmajik_host_int event_count;
static qmajik_host_int random_values[8];
static qmajik_host_int random_count;
static qmajik_host_int random_cursor;
static qmajik_host_int pixel_x[16];
static qmajik_host_int pixel_y[16];
static qmajik_host_int pixel_colour[16];
static qmajik_host_int pixel_count;

static void reset_trace(void)
{
    event_count = 0;
    random_cursor = 0;
}

static void append_event(qmajik_host_int kind, unsigned value)
{
    events[event_count].kind = kind;
    events[event_count].value = value;
    ++event_count;
}

void qmajik_host_sound(unsigned frequency)
{
    frequency = (unsigned short)frequency;
    append_event(EVENT_TONE, frequency);
}

void qmajik_host_nosound(void)
{
    append_event(EVENT_SILENCE, 0);
}

void qmajik_host_delay(unsigned duration)
{
    append_event(EVENT_DELAY, duration);
}

qmajik_host_int qmajik_host_audio_available(void)
{
    return 1;
}

qmajik_host_int qmajik_host_rand(void)
{
    if (random_cursor >= random_count)
        return 0;
    return random_values[random_cursor++];
}

qmajik_host_int qmajik_host_bioskey(qmajik_host_int command)
{
    (void)command;
    return 0;
}

void qmajik_host_putpixel(qmajik_host_int x,
                          qmajik_host_int y,
                          qmajik_host_int colour)
{
    pixel_x[pixel_count] = x;
    pixel_y[pixel_count] = y;
    pixel_colour[pixel_count] = colour;
    ++pixel_count;
}

static qmajik_host_int expect_event(qmajik_host_int index,
                                    qmajik_host_int kind,
                                    unsigned value)
{
    return events[index].kind == kind && events[index].value == value;
}

qmajik_host_int main(void)
{
    reset_trace();
    play_tone_sweep(60, 90, 10, 10);
    if (event_count != 7 ||
        !expect_event(0, EVENT_TONE, 60) ||
        !expect_event(1, EVENT_DELAY, 10) ||
        !expect_event(2, EVENT_TONE, 70) ||
        !expect_event(3, EVENT_DELAY, 10) ||
        !expect_event(4, EVENT_TONE, 80) ||
        !expect_event(5, EVENT_DELAY, 10) ||
        !expect_event(6, EVENT_SILENCE, 0))
        return 1;

    reset_trace();
    play_alternating_tones(20, 50, 3, 2);
    if (event_count != 9 ||
        !expect_event(0, EVENT_TONE, 20) ||
        !expect_event(1, EVENT_DELAY, 3) ||
        !expect_event(2, EVENT_TONE, 50) ||
        !expect_event(3, EVENT_DELAY, 3) ||
        !expect_event(4, EVENT_TONE, 20) ||
        !expect_event(5, EVENT_DELAY, 3) ||
        !expect_event(6, EVENT_TONE, 50) ||
        !expect_event(7, EVENT_DELAY, 3) ||
        !expect_event(8, EVENT_SILENCE, 0))
        return 2;

    machine_pace = 2;
    random_values[0] = 0;
    random_values[1] = 1;
    random_count = 2;
    reset_trace();
    play_random_noise(21, 31000U, 4U);
    if (event_count != 3)
        return 30;
    if (!expect_event(0, EVENT_TONE, 50057U))
        return 31;
    if (!expect_event(1, EVENT_TONE, 50058U))
        return 32;
    if (!expect_event(2, EVENT_SILENCE, 0))
        return 33;

    machine_pace = 1;
    option_sound_enabled = 1;
    reset_trace();
    play_sound_effect(QMAJIK_SOUND_SWEEP_DOUBLE);
    if (event_count != 21 ||
        !expect_event(0, EVENT_TONE, 500) ||
        !expect_event(10, EVENT_SILENCE, 0) ||
        !expect_event(11, EVENT_TONE, 1000) ||
        !expect_event(17, EVENT_TONE, 1150) ||
        !expect_event(19, EVENT_SILENCE, 0) ||
        !expect_event(20, EVENT_SILENCE, 0))
        return 4;

    {
        static unsigned char glyph_bits[] = {128, 128, 64, 0};
        qmajik_packed_bitmap *bitmap = &picture_records[23][0];

        bitmap->byte_count = sizeof(glyph_bits);
        bitmap->width = 9;
        bitmap->height = 2;
        bitmap->bits = glyph_bits;
        picture_records[23][1].byte_count = 0;
        picture_records[23][2].byte_count = 0;
        glyph_plane_colours[0] = 15;
        video_class = 1;
        pixel_count = 0;
        draw_packed_glyph(10, 20, '@');
        if (pixel_count != 3)
            return 50 + pixel_count;
        if (pixel_x[0] != 10 || pixel_y[0] != 20)
            return 61;
        if (pixel_x[1] != 18 || pixel_y[1] != 20)
            return 62;
        if (pixel_x[2] != 11 || pixel_y[2] != 21)
            return 63;
        if (pixel_colour[0] != 15 || pixel_colour[2] != 15)
            return 64;
    }

    return 0;
}
