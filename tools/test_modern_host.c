#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

/* Compile the host as this test's translation unit so its private BGI state
   can be checked without exposing test-only API to the recovered game. */
#include "../recomp/modern/qmajik_modern.c"

static void assert_quit_event_shuts_down_once(void)
{
    SDL_Event event;
    pid_t child;
    int status;

    child = fork();
    assert(child >= 0);
    if (child == 0) {
        assert(host_start());
        qmajik_host_sound(440);
        qmajik_host_delay(200);
        memset(&event, 0, sizeof(event));
        event.type = SDL_EVENT_QUIT;
        assert(SDL_PushEvent(&event));
        host_pump();
        _exit(2);
    }
    assert(waitpid(child, &status, 0) == child);
    assert(WIFEXITED(status));
    assert(WEXITSTATUS(status) == 0);
}

int main(void)
{
    static const unsigned char dos_letter_a[8] = {
        0x38, 0x6c, 0xc6, 0xc6, 0xfe, 0xc6, 0xc6, 0x00
    };
    unsigned char red_plane_image[8] = {
        7, 0, 0, 0,
        0, 128, 0, 0
    };
    unsigned char captured[22];
    unsigned char wipe_image[294];
    SDL_Event event;
    SDL_KeyboardEvent key_event;
    SDL_ScaleMode texture_scale;
    int key;
    int sample;
    int file;
    int queued_tone_bytes;
    int queued_silence_bytes;
    int x;
    int y;
    Uint64 input_wait_started;
    Uint64 speaker_delay_started;

    assert_quit_event_shuts_down_once();
    assert(host_start());
    assert(qmajik_host_audio_available());
    assert(SDL_GetTextureScaleMode(host_texture, &texture_scale));
    assert(texture_scale == SDL_SCALEMODE_NEAREST);

    qmajik_host_settextstyle(0, 0, 0);
    qmajik_host_setusercharsize(17, 48, 6, 10);
    assert(qmajik_host_textwidth("A") == 8);
    assert(qmajik_host_textwidth("ABCD") == 32);
    assert(qmajik_host_textheight("A") == 8);
    assert(memcmp(qmajik_bgi_default_font['A'], dos_letter_a,
                  sizeof(dos_letter_a)) == 0);

    assert(qmajik_host_imagesize(0, 0, 20, 23) == 294);
    qmajik_host_cleardevice();
    assert(host_frame_dirty);
    memset(wipe_image, 0, sizeof(wipe_image));
    qmajik_host_getimage(1, 1, 20, 23, wipe_image);
    for (y = 50; y < 73; ++y)
        for (x = 40; x < 60; ++x)
            qmajik_host_putpixel(x, y, 14);
    qmajik_host_putpixel(60, 72, 14);
    qmajik_host_putimage(40, 50, wipe_image, 0);
    for (y = 50; y < 73; ++y)
        for (x = 40; x < 60; ++x)
            assert(host_get_colour_index(x, y) == 0);
    assert(host_get_colour_index(60, 72) == 14);
    qmajik_host_putimage(0, 0, red_plane_image, 0);
    assert(host_frame_dirty);
    host_present_if_dirty();
    assert(!host_frame_dirty);
    assert(host_get_colour_index(0, 0) == 4);
    memset(captured, 0, sizeof(captured));
    qmajik_host_getimage(0, 0, 7, 0, captured);
    assert(captured[0] == 7 && captured[1] == 0);
    assert(captured[2] == 0 && captured[3] == 0);
    assert(captured[5] == 128);

    memset(&key_event, 0, sizeof(key_event));
    key_event.key = SDLK_UP;
    assert(host_key_value(&key_event) ==
           QMAJIK_HOST_BIOS_UP_SCAN << QMAJIK_HOST_BIOS_SCAN_SHIFT);
    key_event.key = SDLK_A;
    assert((host_key_value(&key_event) & QMAJIK_HOST_BIOS_ASCII_MASK) == 'a');
    key_event.key = SDLK_Q;
    key_event.mod = SDL_KMOD_SHIFT;
    assert((host_key_value(&key_event) & QMAJIK_HOST_BIOS_ASCII_MASK) == 'Q');
    key_event.mod = 0;
    key_event.key = SDLK_KP_8;
    assert(host_key_value(&key_event) ==
           QMAJIK_HOST_BIOS_UP_SCAN << QMAJIK_HOST_BIOS_SCAN_SHIFT);

    /* Exercise SDL event delivery through the polling and BIOS-key queues,
       not just the keycode conversion helper. */
    memset(&event, 0, sizeof(event));
    event.type = SDL_EVENT_KEY_DOWN;
    event.key.type = SDL_EVENT_KEY_DOWN;
    event.key.key = SDLK_KP_1;
    assert(SDL_PushEvent(&event));
    key = qmajik_host_bioskey(1);
    assert(key == QMAJIK_HOST_BIOS_END_SCAN <<
                  QMAJIK_HOST_BIOS_SCAN_SHIFT);
    assert(qmajik_host_bioskey(0) == key);

    memset(&event, 0, sizeof(event));
    event.type = SDL_EVENT_KEY_DOWN;
    event.key.type = SDL_EVENT_KEY_DOWN;
    event.key.key = SDLK_LEFT;
    event.key.repeat = true;
    assert(SDL_PushEvent(&event));
    key = qmajik_host_bioskey(1);
    assert(key == QMAJIK_HOST_BIOS_LEFT_SCAN <<
                  QMAJIK_HOST_BIOS_SCAN_SHIFT);
    assert(qmajik_host_bioskey(0) == key);

    memset(&event, 0, sizeof(event));
    event.type = SDL_EVENT_KEY_DOWN;
    event.key.type = SDL_EVENT_KEY_DOWN;
    event.key.key = SDLK_RIGHT;
    assert(SDL_PushEvent(&event));
    input_wait_started = SDL_GetTicks();
    qmajik_host_spin_delay(2000);
    assert(SDL_GetTicks() - input_wait_started < 50);
    assert(qmajik_host_bioskey(0) ==
           QMAJIK_HOST_BIOS_RIGHT_SCAN << QMAJIK_HOST_BIOS_SCAN_SHIFT);

    qmajik_host_putpixel(5, 5, 2);
    assert(host_frame_dirty);
    input_wait_started = SDL_GetTicks();
    qmajik_host_spin_delay(2000);
    assert(SDL_GetTicks() - input_wait_started >= 100);
    assert(SDL_GetTicks() - input_wait_started < 300);
    assert(!host_frame_dirty);

    file = qmajik_host_file_open("DRAG1.EGA", 0);
    assert(file > 0);
    assert(qmajik_host_file_length(file) == 33486);
    assert(qmajik_host_file_close(file) == 0);

    host_audio_buffer_count = 0;
    host_sound_sample_remainder = 0;
    host_audio_timeline_active = 0;
    assert(SDL_PauseAudioStreamDevice(host_audio_stream));
    assert(SDL_ClearAudioStream(host_audio_stream));
    qmajik_host_sound(440);
    assert(host_audio_buffer_count == 7);
    qmajik_host_sound(440);
    assert(host_audio_buffer_count == 15);
    speaker_delay_started = SDL_GetTicks();
    qmajik_host_delay(20);
    /* Tone duration belongs to the timestamped audio queue.  Sleeping here
       would starve the stream between the intro's short notes. */
    assert(SDL_GetTicks() - speaker_delay_started < 50);
    queued_tone_bytes = SDL_GetAudioStreamQueued(host_audio_stream);
    assert(queued_tone_bytes ==
           (15 + QMAJIK_HOST_AUDIO_RATE / 50) * (int)sizeof(float));
    qmajik_host_nosound();

    /* nosound gates the emulated speaker without draining the device.  A
       following delay is timestamped silence, so one composite footstep's
       rapid noise components remain one continuous stream. */
    assert(SDL_GetAudioStreamQueued(host_audio_stream) == queued_tone_bytes);
    speaker_delay_started = SDL_GetTicks();
    qmajik_host_delay(20);
    assert(SDL_GetTicks() - speaker_delay_started < 50);
    queued_silence_bytes = SDL_GetAudioStreamQueued(host_audio_stream);
    assert(queued_silence_bytes ==
           queued_tone_bytes +
               QMAJIK_HOST_AUDIO_RATE / 50 * (int)sizeof(float));

    assert(SDL_ClearAudioStream(host_audio_stream));
    assert(SDL_ResumeAudioStreamDevice(host_audio_stream));
    for (sample = 0; sample < QMAJIK_HOST_AUDIO_RATE / 20; ++sample)
        qmajik_host_sound(440 + (unsigned)(sample & 31));
    qmajik_host_nosound();
    assert(SDL_GetAudioStreamQueued(host_audio_stream) > 0);
    host_wait_for_audio();
    assert(SDL_GetAudioStreamQueued(host_audio_stream) == 0);
    qmajik_host_shutdown();
    puts("modern host semantics: passed");
    return 0;
}
