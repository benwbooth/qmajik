#ifndef QMAJIK_MODERN
#define QMAJIK_MODERN
#endif
#define QMAJIK_MODERN_IMPLEMENTATION
#include "qmajik_modern.h"

#include <SDL3/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "qmajik_bgi_default_font.h"

enum {
    QMAJIK_HOST_MAX_FILES = 32,
    QMAJIK_HOST_KEY_QUEUE = 64,
    /* Turbo's EGA/VGA imagesize() includes fourteen driver-private bytes
       after the four-byte extent header and planar pixel payload. */
    QMAJIK_HOST_BGI_ALLOCATION_OVERHEAD_BYTES = 18,
    QMAJIK_HOST_BGI_PLANES = 4,
    QMAJIK_HOST_BGI_COPY = 0,
    QMAJIK_HOST_BGI_XOR = 1,
    QMAJIK_HOST_BGI_OR = 2,
    QMAJIK_HOST_BGI_AND = 3,
    QMAJIK_HOST_BGI_NOT = 4,
    QMAJIK_HOST_DEFAULT_WIDTH = 640,
    QMAJIK_HOST_DEFAULT_HEIGHT = 480,
    QMAJIK_HOST_WINDOW_SCALE = 2,
    QMAJIK_HOST_FONT_WIDTH = 8,
    QMAJIK_HOST_FONT_HEIGHT = 8,
    QMAJIK_HOST_PRESENT_INTERVAL_MS = 16,
    QMAJIK_HOST_AUDIO_RATE = 48000,
    QMAJIK_HOST_AUDIO_BUFFER_SAMPLES = 1024,
    /* Keep two to three device quanta queued.  This prevents starvation
       without adding the quarter-second latency that made movement sounds
       trail their completed actions. */
    QMAJIK_HOST_AUDIO_MAX_QUEUED_SAMPLES =
        QMAJIK_HOST_AUDIO_BUFFER_SAMPLES * 3,
    QMAJIK_HOST_AUDIO_WAIT_TIMEOUT_MS = 5000,
    /* The original rising-complex intro ends with 900 random sound() calls
       over 139.5 ms.  At 48 kHz that is 7.44 samples per call; 15/2 keeps
       the recovered CPU-timed noise within one percent of the DOS trace. */
    QMAJIK_HOST_SOUND_SAMPLE_NUMERATOR = 15,
    QMAJIK_HOST_SOUND_SAMPLE_DENOMINATOR = 2,
    /* The original adjustable cursor delay is an empty 16-bit loop.  This
       conversion gives its default value of 2000 a visible 125 ms phase. */
    QMAJIK_HOST_SPIN_ITERATIONS_PER_MS = 16,
    QMAJIK_HOST_MAX_SPIN_DELAY_MS = 500,
    QMAJIK_HOST_INPUT_POLL_INTERVAL_MS = 4,
    QMAJIK_HOST_BIOS_ASCII_MASK = 255,
    QMAJIK_HOST_BIOS_SCAN_SHIFT = 8,
    QMAJIK_HOST_EXTENDED_KEY_BASE = 256,
    QMAJIK_HOST_BIOS_UP_SCAN = 72,
    QMAJIK_HOST_BIOS_DOWN_SCAN = 80,
    QMAJIK_HOST_BIOS_LEFT_SCAN = 75,
    QMAJIK_HOST_BIOS_RIGHT_SCAN = 77,
    QMAJIK_HOST_BIOS_HOME_SCAN = 71,
    QMAJIK_HOST_BIOS_END_SCAN = 79,
    QMAJIK_HOST_BIOS_PAGE_UP_SCAN = 73,
    QMAJIK_HOST_BIOS_PAGE_DOWN_SCAN = 81,
    QMAJIK_HOST_BIOS_INSERT_SCAN = 82,
    QMAJIK_HOST_BIOS_DELETE_SCAN = 83,
    /* Native structs retain the recovered fields but use host-sized
       pointers, so allocations need room for their widened views. */
    QMAJIK_HOST_ALLOCATION_SLOP = 32
};

struct qmajik_host_viewport {
    qmajik_dos_int left;
    qmajik_dos_int top;
    qmajik_dos_int right;
    qmajik_dos_int bottom;
    qmajik_dos_int clip;
};

/* Semantic view of the BGI image passed through getimage()/putimage().
   The trailing array is the four packed colour planes, not an untyped view
   of some unrelated game structure. */
typedef struct qmajik_host_bgi_image {
    unsigned short maximum_x;
    unsigned short maximum_y;
    unsigned char colour_planes[1];
} qmajik_host_bgi_image;

static SDL_Window *host_window;
static SDL_Renderer *host_renderer;
static SDL_Texture *host_texture;
static Uint32 *host_pixels;
static unsigned char *host_colour_indices;
static int host_started;
static int host_width;
static int host_height;
static int host_mode;
static int host_graph_error;
static int host_current_x;
static int host_current_y;
static int host_current_colour;
static int host_background_colour;
static int host_fill_colour;
static int host_line_thickness;
static int host_line_style;
static unsigned host_line_pattern;
static int host_write_mode;
static int host_text_horizontal;
static int host_text_vertical;
static int host_text_direction;
static int host_text_char_size;
static int host_text_x_numerator;
static int host_text_x_denominator;
static int host_text_y_numerator;
static int host_text_y_denominator;
static int host_view_left;
static int host_view_top;
static int host_view_right;
static int host_view_bottom;
static int host_keys[QMAJIK_HOST_KEY_QUEUE];
static int host_key_head;
static int host_key_tail;
static int host_pending_getch_scan;
static int host_automated_keys;
static int host_automated_fast;
static const char *host_automated_input;
static int *host_automated_key_codes;
static size_t host_automated_key_code_count;
static size_t host_automated_key_code_cursor;
static const char *host_frame_dump_path;
static int host_frame_dumped;
static FILE *host_files[QMAJIK_HOST_MAX_FILES];

struct qmajik_host_text_file {
    short level;
    unsigned short flags;
    char descriptor;
    unsigned char hold;
    short buffer_size;
    unsigned char *buffer;
    unsigned char *current;
    unsigned short is_temporary;
    short token;
    FILE *native;
};
static SDL_AudioStream *host_audio_stream;
static float host_audio_buffer[QMAJIK_HOST_AUDIO_BUFFER_SAMPLES];
static int host_audio_buffer_count;
static unsigned host_audio_phase;
static unsigned host_audio_frequency;
static unsigned host_sound_sample_remainder;
static int host_audio_enabled;
static int host_audio_timeline_active;
static int host_clock_calls;
static unsigned long host_random_state = 1UL;
static Uint64 host_last_present;
static int host_frame_dirty;
static int host_quit_requested;
static int host_shutting_down;
static char host_driver_name[] = "EGAVGA";
static char host_graph_errors[96];

static void host_pump(void);

static const Uint32 host_palette[16] = {
    0xff000000UL, 0xff0000aaUL, 0xff00aa00UL, 0xff00aaaaUL,
    0xffaa0000UL, 0xffaa00aaUL, 0xffaa5500UL, 0xffaaaaaaUL,
    0xff555555UL, 0xff5555ffUL, 0xff55ff55UL, 0xff55ffffUL,
    0xffff5555UL, 0xffff55ffUL, 0xffffff55UL, 0xffffffffUL
};

/* BGI image records use blue, red, green, intensity plane order.  VGA
   colour indices use blue, green, red, intensity bit order. */
static const unsigned char host_bgi_plane_colour_bits[4] = {1, 4, 2, 8};

static int host_abs(int value)
{
    return value < 0 ? -value : value;
}

static int host_max(int first, int second)
{
    return first > second ? first : second;
}

static void host_set_error(const char *message)
{
    strncpy(host_graph_errors, message, sizeof(host_graph_errors) - 1);
    host_graph_errors[sizeof(host_graph_errors) - 1] = '\0';
    host_graph_error = 1;
}

static Uint32 host_colour(int colour)
{
    if (colour < 0)
        colour = 0;
    return host_palette[(unsigned)colour & 15U];
}

static void host_maybe_present(void)
{
    Uint64 now;

    if (host_renderer == 0 || !host_frame_dirty)
        return;
    now = SDL_GetTicks();
    if (now - host_last_present >= QMAJIK_HOST_PRESENT_INTERVAL_MS) {
        qmajik_host_present();
        host_last_present = now;
    }
}

static void host_present_if_dirty(void)
{
    if (host_frame_dirty)
        qmajik_host_present();
}

static void host_flush_audio_buffer(void)
{
    int buffer_bytes;
    int queued_bytes;
    int maximum_queued_bytes;
    Uint64 wait_deadline;

    if (host_automated_fast) {
        host_audio_buffer_count = 0;
        return;
    }
    if (host_audio_stream == 0 || host_audio_buffer_count == 0)
        return;
    buffer_bytes = host_audio_buffer_count * (int)sizeof(float);
    queued_bytes = SDL_GetAudioStreamQueued(host_audio_stream);
    maximum_queued_bytes = QMAJIK_HOST_AUDIO_MAX_QUEUED_SAMPLES *
                           (int)sizeof(float);
    wait_deadline = SDL_GetTicks() + QMAJIK_HOST_AUDIO_WAIT_TIMEOUT_MS;
    while (queued_bytes >= 0 &&
           queued_bytes + buffer_bytes > maximum_queued_bytes &&
           SDL_GetTicks() < wait_deadline) {
        host_maybe_present();
        host_pump();
        SDL_Delay(1);
        queued_bytes = SDL_GetAudioStreamQueued(host_audio_stream);
    }
    if (queued_bytes >= 0 &&
        queued_bytes + buffer_bytes > maximum_queued_bytes)
        SDL_ClearAudioStream(host_audio_stream);
    SDL_PutAudioStreamData(host_audio_stream, host_audio_buffer,
                           buffer_bytes);
    host_audio_buffer_count = 0;
}

static void host_wait_for_audio(void)
{
    Uint64 wait_deadline;

    if (host_automated_fast || host_audio_stream == 0)
        return;
    host_flush_audio_buffer();
    wait_deadline = SDL_GetTicks() + QMAJIK_HOST_AUDIO_WAIT_TIMEOUT_MS;
    while (SDL_GetAudioStreamQueued(host_audio_stream) > 0 &&
           SDL_GetTicks() < wait_deadline) {
        host_maybe_present();
        host_pump();
        SDL_Delay(1);
    }
    if (SDL_GetAudioStreamQueued(host_audio_stream) > 0)
        SDL_ClearAudioStream(host_audio_stream);
}

static void host_queue_audio_sample(unsigned frequency)
{
    float sample;

    if (host_automated_fast || host_audio_stream == 0)
        return;
    if (frequency == 0) {
        sample = 0.0f;
    } else {
        host_audio_phase = (host_audio_phase + frequency) %
                           QMAJIK_HOST_AUDIO_RATE;
        sample = host_audio_phase < QMAJIK_HOST_AUDIO_RATE / 2 ?
                 0.12f : -0.12f;
    }
    host_audio_buffer[host_audio_buffer_count++] = sample;
    if (host_audio_buffer_count == QMAJIK_HOST_AUDIO_BUFFER_SAMPLES)
        host_flush_audio_buffer();
}

static void host_queue_audio_milliseconds(unsigned milliseconds)
{
    Uint64 sample_count;

    sample_count = (Uint64)milliseconds * QMAJIK_HOST_AUDIO_RATE / 1000U;
    while (sample_count != 0) {
        host_queue_audio_sample(host_audio_enabled ?
                                host_audio_frequency : 0);
        --sample_count;
    }
    host_flush_audio_buffer();
}

static void host_put(int x, int y, int colour)
{
    int index;

    if (host_pixels == 0 || x < 0 || y < 0 ||
        x >= host_width || y >= host_height)
        return;
    index = y * host_width + x;
    colour &= 15;
    host_pixels[index] = host_colour(colour);
    if (host_colour_indices != 0)
        host_colour_indices[index] = (unsigned char)colour;
    host_frame_dirty = 1;
}

static int host_get_colour_index(int x, int y)
{
    if (host_colour_indices == 0 || x < 0 || y < 0 ||
        x >= host_width || y >= host_height)
        return 0;
    return host_colour_indices[y * host_width + x];
}

static void host_draw_put(int x, int y, int colour)
{
    if (host_write_mode == QMAJIK_HOST_BGI_XOR)
        colour ^= host_get_colour_index(x, y);
    host_put(x, y, colour);
}

static void host_put_image_pixel(int x, int y, int colour, int operation)
{
    int old_colour;

    old_colour = host_get_colour_index(x, y);
    switch (operation) {
    case QMAJIK_HOST_BGI_XOR:
        colour ^= old_colour;
        break;
    case QMAJIK_HOST_BGI_OR:
        colour |= old_colour;
        break;
    case QMAJIK_HOST_BGI_AND:
        colour &= old_colour;
        break;
    case QMAJIK_HOST_BGI_NOT:
        colour = ~colour;
        break;
    default:
        break;
    }
    host_put(x, y, colour & 15);
}

static void host_resize(int width, int height)
{
    if (width <= 0)
        width = QMAJIK_HOST_DEFAULT_WIDTH;
    if (height <= 0)
        height = QMAJIK_HOST_DEFAULT_HEIGHT;

    if (host_texture != 0)
        SDL_DestroyTexture(host_texture);
    host_texture = 0;
    free(host_pixels);
    free(host_colour_indices);
    host_pixels = (Uint32 *)calloc((size_t)width * (size_t)height,
                                   sizeof(Uint32));
    host_colour_indices = (unsigned char *)calloc(
        (size_t)width * (size_t)height, sizeof(unsigned char));
    host_frame_dirty = 1;
    host_width = width;
    host_height = height;
    if (host_renderer != 0) {
        host_texture = SDL_CreateTexture(
            host_renderer, SDL_PIXELFORMAT_ARGB8888,
            SDL_TEXTUREACCESS_STREAMING, width, height);
        if (host_texture != 0)
            SDL_SetTextureScaleMode(host_texture, SDL_SCALEMODE_NEAREST);
        SDL_SetRenderLogicalPresentation(
            host_renderer, width, height,
            SDL_LOGICAL_PRESENTATION_INTEGER_SCALE);
    }
}

static void host_initialize_state(void)
{
    host_width = QMAJIK_HOST_DEFAULT_WIDTH;
    host_height = QMAJIK_HOST_DEFAULT_HEIGHT;
    host_mode = 2;
    host_current_colour = 15;
    host_background_colour = 0;
    host_fill_colour = 15;
    host_line_thickness = 1;
    host_line_style = 0;
    host_line_pattern = 65535U;
    host_write_mode = QMAJIK_HOST_BGI_COPY;
    host_text_horizontal = 0;
    host_text_vertical = 2;
    host_text_direction = 0;
    host_text_char_size = 1;
    host_text_x_numerator = 1;
    host_text_x_denominator = 1;
    host_text_y_numerator = 1;
    host_text_y_denominator = 1;
    host_view_left = 0;
    host_view_top = 0;
    host_view_right = host_width - 1;
    host_view_bottom = host_height - 1;
}

static void host_parse_automated_key_codes(const char *text)
{
    char *end;
    long value;
    size_t capacity;
    int *resized;

    if (text == 0 || *text == '\0')
        return;
    capacity = 16;
    host_automated_key_codes =
        (int *)malloc(capacity * sizeof(*host_automated_key_codes));
    if (host_automated_key_codes == 0) {
        fprintf(stderr, "cannot allocate automated key-code queue\n");
        exit(2);
    }
    while (*text != '\0') {
        while (*text == ' ' || *text == '\t' || *text == ',')
            ++text;
        if (*text == '\0')
            break;
        value = strtol(text, &end, 10);
        if (end == text || value < 0 || value > 511) {
            fprintf(stderr,
                    "invalid QMAJIK_AUTOMATED_KEY_CODES value near: %s\n",
                    text);
            exit(2);
        }
        if (host_automated_key_code_count == capacity) {
            capacity *= 2;
            resized = (int *)realloc(
                host_automated_key_codes,
                capacity * sizeof(*host_automated_key_codes));
            if (resized == 0) {
                fprintf(stderr, "cannot grow automated key-code queue\n");
                exit(2);
            }
            host_automated_key_codes = resized;
        }
        if (value > QMAJIK_HOST_BIOS_ASCII_MASK)
            value = (value - QMAJIK_HOST_EXTENDED_KEY_BASE) <<
                    QMAJIK_HOST_BIOS_SCAN_SHIFT;
        host_automated_key_codes[host_automated_key_code_count++] =
            (int)value;
        text = end;
    }
}

static int host_start(void)
{
    const char *automated_keys;
    const char *automated_key_codes;
    SDL_AudioSpec audio_spec;

    if (host_started)
        return host_pixels != 0;
    host_started = 1;
    host_initialize_state();
    automated_keys = getenv("QMAJIK_AUTOMATED_KEYS");
    if (automated_keys != 0)
        host_automated_keys = atoi(automated_keys);
    automated_key_codes = getenv("QMAJIK_AUTOMATED_KEY_CODES");
    host_parse_automated_key_codes(automated_key_codes);
    host_automated_fast = getenv("QMAJIK_AUTOMATED_FAST") != 0;
    host_automated_input = getenv("QMAJIK_AUTOMATED_INPUT");
    host_frame_dump_path = getenv("QMAJIK_FRAME_DUMP");

    /* Video is required for the game window.  Audio is optional on modern
       hosts, so do not let an unavailable audio backend force the graphics
       path into its headless fallback. */
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        host_set_error(SDL_GetError());
        fprintf(stderr, "SDL video initialization failed: %s\n",
                SDL_GetError());
        host_graph_error = 0;
        host_resize(host_width, host_height);
        return host_pixels != 0;
    }
    if (SDL_InitSubSystem(SDL_INIT_AUDIO)) {
        audio_spec.format = SDL_AUDIO_F32;
        audio_spec.channels = 1;
        audio_spec.freq = QMAJIK_HOST_AUDIO_RATE;
        host_audio_stream = SDL_OpenAudioDeviceStream(
            SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &audio_spec, 0, 0);
        if (host_audio_stream != 0)
            SDL_ResumeAudioStreamDevice(host_audio_stream);
        else
            fprintf(stderr, "SDL audio initialization failed: %s\n",
                    SDL_GetError());
    } else {
        fprintf(stderr, "SDL audio initialization failed: %s\n",
                SDL_GetError());
    }
    host_window = SDL_CreateWindow(
        "Quik Majik Adventure",
        QMAJIK_HOST_DEFAULT_WIDTH * QMAJIK_HOST_WINDOW_SCALE,
        QMAJIK_HOST_DEFAULT_HEIGHT * QMAJIK_HOST_WINDOW_SCALE,
        SDL_WINDOW_RESIZABLE);
    if (host_window == 0) {
        host_set_error(SDL_GetError());
        fprintf(stderr, "SDL window creation failed: %s\n", SDL_GetError());
        host_graph_error = 0;
        host_resize(host_width, host_height);
        return host_pixels != 0;
    }
    host_renderer = SDL_CreateRenderer(host_window, 0);
    if (host_renderer == 0) {
        host_set_error(SDL_GetError());
        fprintf(stderr, "SDL renderer creation failed: %s\n",
                SDL_GetError());
        host_graph_error = 0;
        host_resize(host_width, host_height);
        return host_pixels != 0;
    }

    host_graph_error = 0;
    host_resize(host_width, host_height);
    SDL_ShowWindow(host_window);
    SDL_RaiseWindow(host_window);
    return host_pixels != 0;
}

static int host_bios_key(int scan, int ascii)
{
    return (scan << QMAJIK_HOST_BIOS_SCAN_SHIFT) |
           (ascii & QMAJIK_HOST_BIOS_ASCII_MASK);
}

static int host_key_value(const SDL_KeyboardEvent *event)
{
    SDL_Keycode key;
    SDL_Keymod modifiers;
    int shifted;

    key = event->key;
    modifiers = event->mod;
    shifted = (modifiers & SDL_KMOD_SHIFT) != 0;
    if (key >= SDLK_A && key <= SDLK_Z)
        return host_bios_key(0, (modifiers & SDL_KMOD_CTRL) != 0 ?
            1 + (int)(key - SDLK_A) :
            (shifted ? 'A' : 'a') + (int)(key - SDLK_A));
    if (key >= SDLK_0 && key <= SDLK_9) {
        static const char shifted_digits[] = ")!@#$%^&*(";
        return host_bios_key(0, shifted ? shifted_digits[key - SDLK_0] :
                                         '0' + (int)(key - SDLK_0));
    }
    switch (key) {
    case SDLK_RETURN:
    case SDLK_KP_ENTER: return host_bios_key(28, '\r');
    case SDLK_ESCAPE: return host_bios_key(1, 27);
    case SDLK_BACKSPACE: return host_bios_key(14, '\b');
    case SDLK_TAB: return host_bios_key(15, '\t');
    case SDLK_SPACE: return host_bios_key(57, ' ');
    /* With Num Lock off, DOS reports the keypad as the same navigation
       scan codes as Home/arrow/PgUp/Insert/Delete.  Treat the physical
       keypad consistently regardless of the desktop Num Lock state. */
    case SDLK_KP_7: return host_bios_key(QMAJIK_HOST_BIOS_HOME_SCAN, 0);
    case SDLK_KP_8: return host_bios_key(QMAJIK_HOST_BIOS_UP_SCAN, 0);
    case SDLK_KP_9: return host_bios_key(QMAJIK_HOST_BIOS_PAGE_UP_SCAN, 0);
    case SDLK_KP_4: return host_bios_key(QMAJIK_HOST_BIOS_LEFT_SCAN, 0);
    case SDLK_KP_6: return host_bios_key(QMAJIK_HOST_BIOS_RIGHT_SCAN, 0);
    case SDLK_KP_1: return host_bios_key(QMAJIK_HOST_BIOS_END_SCAN, 0);
    case SDLK_KP_2: return host_bios_key(QMAJIK_HOST_BIOS_DOWN_SCAN, 0);
    case SDLK_KP_3: return host_bios_key(QMAJIK_HOST_BIOS_PAGE_DOWN_SCAN, 0);
    case SDLK_KP_0: return host_bios_key(QMAJIK_HOST_BIOS_INSERT_SCAN, 0);
    case SDLK_KP_PERIOD:
        return host_bios_key(QMAJIK_HOST_BIOS_DELETE_SCAN, 0);
    case SDLK_MINUS: return host_bios_key(12, shifted ? '_' : '-');
    case SDLK_EQUALS: return host_bios_key(13, shifted ? '+' : '=');
    case SDLK_LEFTBRACKET: return host_bios_key(26, shifted ? '{' : '[');
    case SDLK_RIGHTBRACKET: return host_bios_key(27, shifted ? '}' : ']');
    case SDLK_BACKSLASH: return host_bios_key(43, shifted ? '|' : '\\');
    case SDLK_SEMICOLON: return host_bios_key(39, shifted ? ':' : ';');
    case SDLK_APOSTROPHE: return host_bios_key(40, shifted ? '"' : '\'');
    case SDLK_GRAVE: return host_bios_key(41, shifted ? '~' : '`');
    case SDLK_COMMA: return host_bios_key(51, shifted ? '<' : ',');
    case SDLK_PERIOD: return host_bios_key(52, shifted ? '>' : '.');
    case SDLK_SLASH: return host_bios_key(53, shifted ? '?' : '/');
    case SDLK_UP: return host_bios_key(QMAJIK_HOST_BIOS_UP_SCAN, 0);
    case SDLK_DOWN: return host_bios_key(QMAJIK_HOST_BIOS_DOWN_SCAN, 0);
    case SDLK_LEFT: return host_bios_key(QMAJIK_HOST_BIOS_LEFT_SCAN, 0);
    case SDLK_RIGHT: return host_bios_key(QMAJIK_HOST_BIOS_RIGHT_SCAN, 0);
    case SDLK_HOME: return host_bios_key(QMAJIK_HOST_BIOS_HOME_SCAN, 0);
    case SDLK_END: return host_bios_key(QMAJIK_HOST_BIOS_END_SCAN, 0);
    case SDLK_PAGEUP: return host_bios_key(QMAJIK_HOST_BIOS_PAGE_UP_SCAN, 0);
    case SDLK_PAGEDOWN: return host_bios_key(QMAJIK_HOST_BIOS_PAGE_DOWN_SCAN, 0);
    case SDLK_INSERT: return host_bios_key(QMAJIK_HOST_BIOS_INSERT_SCAN, 0);
    case SDLK_DELETE: return host_bios_key(QMAJIK_HOST_BIOS_DELETE_SCAN, 0);
    case SDLK_F1: return host_bios_key(59, 0);
    case SDLK_F2: return host_bios_key(60, 0);
    case SDLK_F3: return host_bios_key(61, 0);
    case SDLK_F4: return host_bios_key(62, 0);
    case SDLK_F5: return host_bios_key(63, 0);
    case SDLK_F6: return host_bios_key(64, 0);
    case SDLK_F7: return host_bios_key(65, 0);
    case SDLK_F8: return host_bios_key(66, 0);
    case SDLK_F9: return host_bios_key(67, 0);
    case SDLK_F10: return host_bios_key(68, 0);
    case SDLK_F11: return host_bios_key(133, 0);
    case SDLK_F12: return host_bios_key(134, 0);
    default: return 0;
    }
}

static void host_queue_key(int key)
{
    int next;

    if (key == 0)
        return;
    next = (host_key_tail + 1) % QMAJIK_HOST_KEY_QUEUE;
    if (next == host_key_head)
        return;
    host_keys[host_key_tail] = key;
    host_key_tail = next;
}

static void host_pump(void)
{
    SDL_Event event;
    int key;

    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_EVENT_QUIT)
            host_quit_requested = 1;
        else if (event.type == SDL_EVENT_KEY_DOWN) {
            key = host_key_value(&event.key);
            host_queue_key(key);
        }
    }
    if (host_quit_requested && !host_shutting_down) {
        host_quit_requested = 0;
        qmajik_host_shutdown();
        exit(0);
    }
}

static int host_pop_key(void)
{
    int key;

    if (host_key_head == host_key_tail)
        return 0;
    key = host_keys[host_key_head];
    host_key_head = (host_key_head + 1) % QMAJIK_HOST_KEY_QUEUE;
    return key;
}

static int host_scaled_font_width(void)
{
    int scale;

    if (host_text_char_size > 0)
        return QMAJIK_HOST_FONT_WIDTH * host_text_char_size;
    if (host_text_x_denominator <= 0)
        return QMAJIK_HOST_FONT_WIDTH;
    /* DEFAULT_FONT is an 8x8 bitmap font.  BGI applies an integral bitmap
       magnification and clamps sub-unit user ratios to the normal 1x cell;
       it does not resample the ROM glyph into a smaller raster. */
    scale = (host_text_x_numerator + host_text_x_denominator - 1) /
            host_text_x_denominator;
    return QMAJIK_HOST_FONT_WIDTH * host_max(1, scale);
}

static int host_scaled_font_height(void)
{
    int scale;

    if (host_text_char_size > 0)
        return QMAJIK_HOST_FONT_HEIGHT * host_text_char_size;
    if (host_text_y_denominator <= 0)
        return QMAJIK_HOST_FONT_HEIGHT;
    scale = (host_text_y_numerator + host_text_y_denominator - 1) /
            host_text_y_denominator;
    return QMAJIK_HOST_FONT_HEIGHT * host_max(1, scale);
}

static void host_draw_char(int x, int y, int character)
{
    int source_row;
    int source_column;
    int width;
    int height;
    int output_x;
    int output_y;
    unsigned char bits;

    width = host_scaled_font_width();
    height = host_scaled_font_height();
    for (output_y = 0; output_y < height; ++output_y) {
        source_row = output_y * QMAJIK_HOST_FONT_HEIGHT / height;
        bits = qmajik_bgi_default_font[(unsigned char)character][source_row];
        for (output_x = 0; output_x < width; ++output_x) {
            source_column = output_x * QMAJIK_HOST_FONT_WIDTH / width;
            if ((bits & (1U << (7 - source_column))) != 0) {
                if (host_text_direction == 0)
                    host_draw_put(x + output_x, y + output_y,
                                  host_current_colour);
                else
                    host_draw_put(x + output_y, y - output_x,
                                  host_current_colour);
            }
        }
    }
}

static void host_draw_text(int x, int y, const char *text)
{
    int width;
    int index;
    int height;
    int advance;

    if (text == 0)
        return;
    width = qmajik_host_textwidth(text);
    height = qmajik_host_textheight(text);
    if (host_text_horizontal == 1)
        x -= width / 2;
    else if (host_text_horizontal == 2)
        x -= width;
    if (host_text_vertical == 1)
        y -= height / 2;
    else if (host_text_vertical == 0)
        y -= height - 1;
    advance = host_text_direction == 0 ? host_scaled_font_width() :
                                         host_scaled_font_height();
    for (index = 0; text[index] != '\0'; ++index)
        if (host_text_direction == 0)
            host_draw_char(x + index * advance, y,
                           (unsigned char)text[index]);
        else
            host_draw_char(x, y - index * advance,
                           (unsigned char)text[index]);
    if (host_text_direction == 0) {
        host_current_x = x + width;
        host_current_y = y;
    } else {
        host_current_x = x;
        host_current_y = y - width;
    }
}

static unsigned host_active_line_pattern(void)
{
    switch (host_line_style) {
    case 1: return 0xccccU;
    case 2: return 0xfc78U;
    case 3: return 0xf8f8U;
    case 4: return host_line_pattern;
    default: return 0xffffU;
    }
}

static void host_draw_line_point(int x, int y, int thickness)
{
    int radius;
    int dx;
    int dy;

    radius = thickness / 2;
    for (dy = -radius; dy <= radius; ++dy)
        for (dx = -radius; dx <= radius; ++dx)
            host_draw_put(x + dx, y + dy, host_current_colour);
}

static void host_draw_line(int left, int top, int right, int bottom)
{
    int dx;
    int dy;
    int sx;
    int sy;
    int error;
    int twice;
    int thick;
    int pattern_index;
    unsigned pattern;

    dx = host_abs(right - left);
    dy = host_abs(bottom - top);
    sx = left < right ? 1 : -1;
    sy = top < bottom ? 1 : -1;
    error = dx - dy;
    thick = host_max(1, host_line_thickness);
    pattern = host_active_line_pattern();
    pattern_index = 0;
    for (;;) {
        if ((pattern & (1U << (15 - (pattern_index & 15)))) != 0)
            host_draw_line_point(left, top, thick);
        ++pattern_index;
        if (left == right && top == bottom)
            break;
        twice = error * 2;
        if (twice > -dy) {
            error -= dy;
            left += sx;
        }
        if (twice < dx) {
            error += dx;
            top += sy;
        }
    }
}

static void host_draw_circle(int x, int y, int radius)
{
    int point_x;
    int point_y;
    int decision;

    point_x = radius;
    point_y = 0;
    decision = 1 - radius;
    while (point_x >= point_y) {
        host_draw_put(x + point_x, y + point_y, host_current_colour);
        host_draw_put(x + point_y, y + point_x, host_current_colour);
        host_draw_put(x - point_y, y + point_x, host_current_colour);
        host_draw_put(x - point_x, y + point_y, host_current_colour);
        host_draw_put(x - point_x, y - point_y, host_current_colour);
        host_draw_put(x - point_y, y - point_x, host_current_colour);
        host_draw_put(x + point_y, y - point_x, host_current_colour);
        host_draw_put(x + point_x, y - point_y, host_current_colour);
        ++point_y;
        if (decision <= 0)
            decision += 2 * point_y + 1;
        else {
            --point_x;
            decision += 2 * (point_y - point_x) + 1;
        }
    }
}

void qmajik_host_initgraph(qmajik_dos_int *driver,
                           qmajik_dos_int *mode,
                           char *driver_path)
{
    (void)driver_path;
    if (!host_start())
        return;
    host_mode = 2;
    host_resize(QMAJIK_HOST_DEFAULT_WIDTH, QMAJIK_HOST_DEFAULT_HEIGHT);
    if (driver != 0)
        *driver = 0;
    if (mode != 0)
        *mode = host_mode;
}

void qmajik_host_closegraph(void)
{
    qmajik_host_present();
}

void qmajik_host_restorecrtmode(void)
{
    qmajik_host_present();
}

int qmajik_host_graphresult(void)
{
    return host_graph_error;
}

void *qmajik_host_grapherrormsg(int error_code)
{
    if (error_code == 0)
        return (void *)"No error";
    if (host_graph_errors[0] != '\0')
        return host_graph_errors;
    return (void *)"SDL graphics initialization failed";
}

void *qmajik_host_getdrivername(void)
{
    return host_driver_name;
}

int qmajik_host_getgraphmode(void)
{
    return host_mode;
}

void qmajik_host_setgraphmode(int mode)
{
    if (!host_start())
        return;
    host_mode = mode;
    if (mode == 2)
        host_resize(640, 480);
    else if (mode == 4)
        host_resize(640, 200);
    else if (mode == 0)
        host_resize(640, 200);
    else
        host_resize(640, 350);
}

int qmajik_host_cleardevice(void)
{
    size_t count;

    if (host_pixels == 0)
        return 0;
    count = (size_t)host_width * (size_t)host_height;
    while (count != 0) {
        --count;
        host_pixels[count] = host_colour(host_background_colour);
        if (host_colour_indices != 0)
            host_colour_indices[count] =
                (unsigned char)(host_background_colour & 15);
    }
    host_current_x = 0;
    host_current_y = 0;
    host_frame_dirty = 1;
    return 0;
}

void qmajik_host_setcolor(int color)
{
    host_current_colour = color;
}

void qmajik_host_setbkcolor(int color)
{
    host_background_colour = color;
}

void qmajik_host_setfillstyle(int pattern, int color)
{
    (void)pattern;
    host_fill_colour = color;
}

void qmajik_host_setlinestyle(int style, unsigned pattern, int thickness)
{
    host_line_style = style;
    host_line_pattern = pattern;
    host_line_thickness = thickness;
}

void qmajik_host_setwritemode(int mode)
{
    host_write_mode = mode;
}

void qmajik_host_settextjustify(int horizontal, int vertical)
{
    host_text_horizontal = horizontal;
    host_text_vertical = vertical;
}

void qmajik_host_settextstyle(int font, int direction, int char_size)
{
    (void)font;
    host_text_direction = direction;
    host_text_char_size = char_size;
}

void qmajik_host_setusercharsize(int x_numerator, int x_denominator,
                                 int y_numerator, int y_denominator)
{
    host_text_x_numerator = x_numerator;
    host_text_x_denominator = x_denominator;
    host_text_y_numerator = y_numerator;
    host_text_y_denominator = y_denominator;
}

void qmajik_host_getviewsettings(void *settings)
{
    struct qmajik_host_viewport *viewport;

    if (settings == 0)
        return;
    viewport = (struct qmajik_host_viewport *)settings;
    viewport->left = host_view_left;
    viewport->top = host_view_top;
    viewport->right = host_view_right;
    viewport->bottom = host_view_bottom;
    viewport->clip = 1;
}

int qmajik_host_getx(void)
{
    return host_current_x;
}

int qmajik_host_gety(void)
{
    return host_current_y;
}

int qmajik_host_moveto(int x, int y)
{
    host_current_x = x;
    host_current_y = y;
    return 0;
}

void qmajik_host_gotoxy(int column, int row)
{
    host_current_x = column * 8;
    host_current_y = row * 8;
}

int qmajik_host_textheight(const char *text)
{
    (void)text;
    return host_text_direction == 0 ? host_scaled_font_height() :
                                      host_scaled_font_width();
}

int qmajik_host_textwidth(const char *text)
{
    if (text == 0)
        return 0;
    return (int)strlen(text) *
           (host_text_direction == 0 ? host_scaled_font_width() :
                                       host_scaled_font_height());
}

void qmajik_host_outtext(const char *text)
{
    host_draw_text(host_current_x, host_current_y, text);
}

void qmajik_host_outtextxy(int x, int y, const char *text)
{
    host_draw_text(x, y, text);
}

void qmajik_host_putpixel(int x, int y, int color)
{
    host_draw_put(x, y, color);
    host_current_x = x;
    host_current_y = y;
}

void qmajik_host_rectangle(int left, int top, int right, int bottom)
{
    host_draw_line(left, top, right, top);
    host_draw_line(right, top, right, bottom);
    host_draw_line(right, bottom, left, bottom);
    host_draw_line(left, bottom, left, top);
}

void qmajik_host_line(int left, int top, int right, int bottom)
{
    host_draw_line(left, top, right, bottom);
    host_current_x = right;
    host_current_y = bottom;
}

void qmajik_host_circle(int x, int y, int radius)
{
    host_draw_circle(x, y, radius);
}

int qmajik_host_imagesize(int left, int top, int right, int bottom)
{
    int width;
    int height;
    int plane_bytes;

    width = host_abs(right - left);
    height = host_abs(bottom - top);
    if (width == 0)
        width = 1;
    if (height == 0)
        height = 1;
    plane_bytes = (width + 7) / 8;
    return QMAJIK_HOST_BGI_ALLOCATION_OVERHEAD_BYTES +
           height * plane_bytes * QMAJIK_HOST_BGI_PLANES;
}

void qmajik_host_getimage(int left, int top, int right, int bottom,
                          void *image)
{
    qmajik_host_bgi_image *image_record;
    int x;
    int y;
    int width;
    int height;
    int plane;
    int plane_bytes;
    int row_offset;
    int colour;
    int bit;

    if (image == 0)
        return;
    if (left > right) {
        x = left;
        left = right;
        right = x;
    }
    if (top > bottom) {
        y = top;
        top = bottom;
        bottom = y;
    }
    /* getimage includes both endpoints.  Callers intentionally pass
       dimensions, rather than maximum coordinates, to imagesize(). */
    width = right - left + 1;
    height = bottom - top + 1;
    image_record = (qmajik_host_bgi_image *)image;
    image_record->maximum_x = (unsigned short)(width - 1);
    image_record->maximum_y = (unsigned short)(height - 1);
    plane_bytes = (width + 7) / 8;
    memset(image_record->colour_planes, 0,
           (size_t)height * (size_t)plane_bytes *
               QMAJIK_HOST_BGI_PLANES);
    for (y = 0; y < height; ++y) {
        row_offset = y * plane_bytes * QMAJIK_HOST_BGI_PLANES;
        for (x = 0; x < width; ++x) {
            colour = 0;
            if (host_colour_indices != 0 &&
                left + x >= 0 && left + x < host_width &&
                top + y >= 0 && top + y < host_height)
                colour = host_colour_indices[
                    (top + y) * host_width + left + x];
            bit = 7 - (x & 7);
            for (plane = 0; plane < QMAJIK_HOST_BGI_PLANES; ++plane)
                if ((colour & host_bgi_plane_colour_bits[plane]) != 0)
                    image_record->colour_planes[
                        row_offset + plane * plane_bytes + (x >> 3)] |=
                        (unsigned char)(1U << bit);
        }
    }
}

int qmajik_host_putimage(int left, int top, void *image, int operation)
{
    qmajik_host_bgi_image *image_record;
    int width;
    int height;
    int x;
    int y;
    int plane;
    int plane_bytes;
    int colour;
    int bit;
    int row_offset;

    if (image == 0)
        return 0;
    image_record = (qmajik_host_bgi_image *)image;
    /* Turbo BGI stores inclusive X/Y extents followed by one scanline
       from each of the four EGA/VGA image-record planes. */
    width = (int)image_record->maximum_x + 1;
    height = (int)image_record->maximum_y + 1;
    plane_bytes = (width + 7) / 8;
    for (y = 0; y < height; ++y) {
        row_offset = y * plane_bytes * QMAJIK_HOST_BGI_PLANES;
        for (x = 0; x < width; ++x) {
            colour = 0;
            bit = 7 - (x & 7);
            for (plane = 0; plane < QMAJIK_HOST_BGI_PLANES; ++plane)
                if (image_record->colour_planes[
                        row_offset + plane * plane_bytes + (x >> 3)] &
                    (1U << bit))
                    colour |= host_bgi_plane_colour_bits[plane];
            host_put_image_pixel(left + x, top + y, colour, operation);
        }
    }
    host_current_x = left;
    host_current_y = top;
    return 0;
}

int qmajik_host_bioskey(int command)
{
    int key;

    host_pump();
    if (command != 0) {
        host_maybe_present();
        if (host_automated_key_code_cursor <
                host_automated_key_code_count)
            return host_automated_key_codes[
                host_automated_key_code_cursor];
        if (host_automated_input != 0 && *host_automated_input != '\0')
            return (unsigned char)*host_automated_input;
        if (host_automated_keys > 0)
            return ' ';
        if (host_key_head != host_key_tail)
            return host_keys[host_key_head];
        if (!host_frame_dumped && host_frame_dump_path != 0 &&
            *host_frame_dump_path != '\0' && host_colour_indices != 0) {
            FILE *frame_file;

            frame_file = fopen(host_frame_dump_path, "wb");
            if (frame_file == 0) {
                fprintf(stderr, "cannot write frame dump %s\n",
                        host_frame_dump_path);
                exit(2);
            }
            fprintf(frame_file, "P5\n%d %d\n255\n", host_width, host_height);
            if (fwrite(host_colour_indices, 1,
                       (size_t)host_width * (size_t)host_height,
                       frame_file) !=
                (size_t)host_width * (size_t)host_height) {
                fprintf(stderr, "cannot complete frame dump %s\n",
                        host_frame_dump_path);
                fclose(frame_file);
                exit(2);
            }
            fclose(frame_file);
            host_frame_dumped = 1;
        }
        /* DOS cursor animation used calibrated busy loops.  Yield briefly on
           a native host so an idle player turn does not consume a core.  The
           same poll is also the final flush point for a frame drawn faster
           than the presentation interval, such as the three-part title. */
        SDL_Delay(1);
        return 0;
    }
    host_present_if_dirty();
    if (host_automated_key_code_cursor < host_automated_key_code_count)
        return host_automated_key_codes[host_automated_key_code_cursor++];
    if (host_automated_input != 0 && *host_automated_input != '\0')
        return (unsigned char)*host_automated_input++;
    if (host_automated_keys > 0) {
        --host_automated_keys;
        return ' ';
    }
    do {
        host_pump();
        key = host_pop_key();
        if (key == 0) {
            qmajik_host_present();
            SDL_Delay(10);
        }
    } while (key == 0);
    return key;
}

int qmajik_host_getch(void)
{
    int key;
    int ascii;

    host_present_if_dirty();

    if (host_pending_getch_scan != 0) {
        key = host_pending_getch_scan;
        host_pending_getch_scan = 0;
        return key;
    }

    if (host_automated_input != 0 && *host_automated_input != '\0')
        return (unsigned char)*host_automated_input++;
    if (host_automated_keys > 0) {
        --host_automated_keys;
        return ' ';
    }
    for (;;) {
        host_pump();
        key = host_pop_key();
        if (key != 0) {
            ascii = key & QMAJIK_HOST_BIOS_ASCII_MASK;
            if (ascii != 0)
                return ascii;
            host_pending_getch_scan =
                key >> QMAJIK_HOST_BIOS_SCAN_SHIFT;
            return 0;
        }
        qmajik_host_present();
        SDL_Delay(10);
    }
}

int qmajik_host_kbhit(void)
{
    host_pump();
    return host_automated_key_code_cursor < host_automated_key_code_count ||
           host_pending_getch_scan != 0 || host_key_head != host_key_tail;
}

int qmajik_host_getc(void *stream)
{
    (void)stream;
    return qmajik_host_getch();
}

int qmajik_host_fflush(void *stream)
{
    (void)stream;
    host_pump();
    host_key_head = host_key_tail;
    host_pending_getch_scan = 0;
    return 0;
}

void qmajik_host_delay(unsigned milliseconds)
{
    if (host_automated_fast) {
        host_pump();
        host_present_if_dirty();
        return;
    }
    if (host_audio_timeline_active) {
        /* sound(), delay(), and nosound() describe one timestamped speaker
           timeline.  Queue both tones and intentional silence while earlier
           samples are pending; sleeping here would let the previous tone
           consume the rest and then append the next tone without that rest. */
        if (!host_audio_enabled && host_audio_buffer_count == 0 &&
            (host_audio_stream == 0 ||
             SDL_GetAudioStreamQueued(host_audio_stream) <= 0)) {
            host_audio_timeline_active = 0;
        } else {
            host_queue_audio_milliseconds(milliseconds);
            host_maybe_present();
            host_pump();
            return;
        }
    }
    if (host_audio_enabled) {
        host_audio_timeline_active = 1;
        host_queue_audio_milliseconds(milliseconds);
        host_maybe_present();
        host_pump();
        return;
    }
    host_present_if_dirty();
    SDL_Delay(milliseconds);
    host_pump();
}

void qmajik_host_spin_delay(qmajik_dos_int iterations)
{
    unsigned milliseconds;
    unsigned interval;

    if (iterations <= 0) {
        qmajik_host_present();
        host_pump();
        return;
    }
    milliseconds = ((unsigned)iterations +
                    QMAJIK_HOST_SPIN_ITERATIONS_PER_MS - 1) /
                   QMAJIK_HOST_SPIN_ITERATIONS_PER_MS;
    if (milliseconds > QMAJIK_HOST_MAX_SPIN_DELAY_MS)
        milliseconds = QMAJIK_HOST_MAX_SPIN_DELAY_MS;
    while (milliseconds != 0) {
        interval = milliseconds < QMAJIK_HOST_INPUT_POLL_INTERVAL_MS ?
                   milliseconds : QMAJIK_HOST_INPUT_POLL_INTERVAL_MS;
        qmajik_host_delay(interval);
        if (host_key_head != host_key_tail ||
            host_pending_getch_scan != 0)
            return;
        milliseconds -= interval;
    }
}

int qmajik_host_audio_available(void)
{
    return host_audio_stream != 0;
}

void qmajik_host_sound(unsigned frequency)
{
    unsigned sample_count;

    /* Turbo's sound() parameter is a 16-bit unsigned int.  Recovered
       expressions must retain that wrap even though host C promotes their
       16-bit operands to its 32-bit int before this boundary. */
    frequency = (unsigned short)frequency;
    host_audio_frequency = frequency;
    host_audio_enabled = frequency != 0;
    if (host_audio_stream != 0)
        host_audio_timeline_active = 1;
    /* Explicit delay() calls add their exact recovered duration.  Tight
       noise loops have no delay, so assign each sound() call the instruction-
       timing quantum measured from the original executable. */
    host_sound_sample_remainder += QMAJIK_HOST_SOUND_SAMPLE_NUMERATOR;
    sample_count = host_sound_sample_remainder /
                   QMAJIK_HOST_SOUND_SAMPLE_DENOMINATOR;
    host_sound_sample_remainder %= QMAJIK_HOST_SOUND_SAMPLE_DENOMINATOR;
    while (sample_count != 0) {
        host_queue_audio_sample(frequency);
        --sample_count;
    }
}

void qmajik_host_nosound(void)
{
    /* Gate the speaker at the current emulated timestamp, but keep already
       generated samples queued.  Draining here inserted a host scheduling
       gap at every noise component, turning one footstep into several knocks
       and adding clicks between the intro's short notes. */
    host_audio_enabled = 0;
    host_audio_frequency = 0;
    host_flush_audio_buffer();
}

long qmajik_host_clock(void)
{
    /* The only recovered clock() use is the startup PC-speed calibration.
       Its empty spin loops are optimized away by the modern compiler, so
       report a stable slowest-class interval and avoid enormous silent
       speaker loops. */
    if (host_clock_calls++ == 0)
        return 0L;
    if (host_clock_calls == 2)
        return 20L;
    return (long)clock();
}

long qmajik_host_time(void *timer, int unused_timezone)
{
    time_t now;

    (void)timer;
    (void)unused_timezone;
    now = time((time_t *)0);
    return (long)now;
}

int qmajik_host_rand(void)
{
    /* Borland's 32-bit linear-congruential state and 15-bit result. */
    host_random_state = host_random_state * 22695477UL + 1UL;
    return (int)((host_random_state >> 16) & 32767UL);
}

void qmajik_host_srand(unsigned short seed)
{
    const char *fixed_seed;

    fixed_seed = getenv("QMAJIK_RANDOM_SEED");
    if (fixed_seed != 0 && *fixed_seed != '\0')
        seed = (unsigned short)strtoul(fixed_seed, (char **)0, 10);
    host_random_state = (unsigned long)seed;
}

qmajik_dos_int qmajik_host_abs(qmajik_dos_int value)
{
    return value < 0 ? -value : value;
}

char *qmajik_host_itoa(int value, char *text, int radix)
{
    char reversed[34];
    unsigned long magnitude;
    unsigned long base;
    int negative;
    int length;
    int index;

    if (text == 0 || radix < 2 || radix > 36)
        return text;
    negative = value < 0 && radix == 10;
    magnitude = negative ? (unsigned long)(-(long)value) :
                            (unsigned long)value;
    base = (unsigned long)radix;
    length = 0;
    do {
        unsigned long digit;
        digit = magnitude % base;
        reversed[length++] = (char)(digit < 10UL ?
            '0' + (int)digit : 'A' + (int)(digit - 10UL));
        magnitude /= base;
    } while (magnitude != 0UL);
    if (negative)
        reversed[length++] = '-';
    for (index = 0; index < length; ++index)
        text[index] = reversed[length - index - 1];
    text[length] = '\0';
    return text;
}

static void host_path(char *destination, size_t capacity, const char *path)
{
    const char *root;
    size_t index;
    size_t length;

    root = getenv("QMAJIK_GAME_ROOT");
    if (root == 0 || root[0] == '\0')
        root = QMAJIK_DEFAULT_GAME_ROOT;
    length = strlen(root);
    if (length + 1 < capacity) {
        strcpy(destination, root);
        if (length != 0 && destination[length - 1] != '/')
            strcat(destination, "/");
    } else {
        destination[0] = '\0';
    }
    index = strlen(destination);
    while (*path != '\0' && index + 1 < capacity) {
        destination[index++] = *path == '\\' ? '/' : *path;
        ++path;
    }
    destination[index] = '\0';
}

static void host_uppercase_filename(char *path)
{
    char *filename;
    char *cursor;

    filename = path;
    for (cursor = path; *cursor != '\0'; ++cursor)
        if (*cursor == '/')
            filename = cursor + 1;
    for (cursor = filename; *cursor != '\0'; ++cursor)
        if (*cursor >= 'a' && *cursor <= 'z')
            *cursor = (char)(*cursor - ('a' - 'A'));
}

static FILE *host_open_existing(const char *path, const char *mode)
{
    char uppercase_path[512];
    FILE *file;

    file = fopen(path, mode);
    if (file != 0)
        return file;
    strcpy(uppercase_path, path);
    host_uppercase_filename(uppercase_path);
    return fopen(uppercase_path, mode);
}

void *qmajik_host_fopen(const char *path, const char *mode)
{
    struct qmajik_host_text_file *file;
    char native_path[512];

    file = (struct qmajik_host_text_file *)malloc(sizeof(*file));
    if (file == 0)
        return 0;
    host_path(native_path, sizeof(native_path), path);
    file->native = host_open_existing(native_path, mode);
    if (file->native == 0) {
        free(file);
        return 0;
    }
    file->level = 0;
    file->flags = 0;
    file->descriptor = 0;
    file->hold = 0;
    file->buffer_size = 0;
    file->buffer = 0;
    file->current = 0;
    file->is_temporary = 0;
    file->token = 0;
    return file;
}

int qmajik_host_fgetc(void *opaque_file)
{
    struct qmajik_host_text_file *file;
    int character;

    file = (struct qmajik_host_text_file *)opaque_file;
    if (file == 0 || file->native == 0)
        return EOF;
    character = fgetc(file->native);
    return character == EOF ? EOF : (unsigned char)character;
}

int qmajik_host_fclose(void *opaque_file)
{
    struct qmajik_host_text_file *file;
    int result;

    file = (struct qmajik_host_text_file *)opaque_file;
    if (file == 0)
        return EOF;
    result = fclose(file->native);
    free(file);
    return result;
}

int qmajik_host_file_open(const char *path, int flags, ...)
{
    char native_path[512];
    const char *mode;
    FILE *file;
    int index;
    host_path(native_path, sizeof(native_path), path);
    mode = (flags & 0x0004) != 0 ? "rb+" : "rb";
    file = host_open_existing(native_path, mode);
    if (file == 0 && (flags & 0x0100) != 0)
        file = fopen(native_path, "wb+");
    if (file == 0)
        return -1;
    for (index = 0; index < QMAJIK_HOST_MAX_FILES; ++index)
        if (host_files[index] == 0) {
            host_files[index] = file;
            return index + 1;
        }
    fclose(file);
    return -1;
}

int qmajik_host_file_read(int handle, void *buffer, unsigned count)
{
    FILE *file;

    if (handle <= 0 || handle > QMAJIK_HOST_MAX_FILES)
        return -1;
    file = host_files[handle - 1];
    if (file == 0)
        return -1;
    return (int)fread(buffer, 1, count, file);
}

int qmajik_host_file_close(int handle)
{
    int result;

    if (handle <= 0 || handle > QMAJIK_HOST_MAX_FILES ||
        host_files[handle - 1] == 0)
        return -1;
    result = fclose(host_files[handle - 1]);
    host_files[handle - 1] = 0;
    return result;
}

int qmajik_host_file_length(int handle)
{
    FILE *file;
    long current;
    long length;

    if (handle <= 0 || handle > QMAJIK_HOST_MAX_FILES)
        return -1;
    file = host_files[handle - 1];
    if (file == 0)
        return -1;
    current = ftell(file);
    if (current < 0)
        return -1;
    if (fseek(file, 0L, SEEK_END) != 0)
        return -1;
    length = ftell(file);
    fseek(file, current, SEEK_SET);
    return (int)length;
}

void *qmajik_host_farmalloc(unsigned long bytes)
{
    unsigned long native_bytes;

    if (bytes == 0)
        bytes = 1;
    /* Turbo C's allocation constants describe 16-bit structs.  Recovered
       native objects retain their semantic fields but use host pointer and
       alignment widths, so leave room for the larger host representation. */
    if (bytes > 0xffffffffUL / QMAJIK_HOST_ALLOCATION_SLOP)
        native_bytes = bytes;
    else
        native_bytes = bytes * QMAJIK_HOST_ALLOCATION_SLOP;
    return malloc((size_t)native_bytes);
}

void qmajik_host_farfree(void *memory)
{
    free(memory);
}

void qmajik_host_present(void)
{
    if (host_renderer == 0 || host_texture == 0 || host_pixels == 0)
        return;
    host_pump();
    SDL_UpdateTexture(host_texture, 0, host_pixels,
                      host_width * (int)sizeof(Uint32));
    SDL_RenderClear(host_renderer);
    SDL_RenderTexture(host_renderer, host_texture, 0, 0);
    SDL_RenderPresent(host_renderer);
    host_frame_dirty = 0;
}

void qmajik_host_shutdown(void)
{
    int index;

    if (host_shutting_down)
        return;
    host_shutting_down = 1;
    for (index = 0; index < QMAJIK_HOST_MAX_FILES; ++index)
        if (host_files[index] != 0) {
            fclose(host_files[index]);
            host_files[index] = 0;
        }
    host_wait_for_audio();
    if (host_audio_stream != 0)
        SDL_DestroyAudioStream(host_audio_stream);
    if (host_texture != 0)
        SDL_DestroyTexture(host_texture);
    if (host_renderer != 0)
        SDL_DestroyRenderer(host_renderer);
    if (host_window != 0)
        SDL_DestroyWindow(host_window);
    host_texture = 0;
    host_renderer = 0;
    host_window = 0;
    host_audio_stream = 0;
    host_audio_buffer_count = 0;
    host_audio_phase = 0;
    host_sound_sample_remainder = 0;
    host_audio_enabled = 0;
    host_audio_frequency = 0;
    host_audio_timeline_active = 0;
    host_automated_fast = 0;
    free(host_automated_key_codes);
    host_automated_key_codes = 0;
    host_automated_key_code_count = 0;
    host_automated_key_code_cursor = 0;
    host_frame_dump_path = 0;
    host_frame_dumped = 0;
    host_quit_requested = 0;
    host_started = 0;
    free(host_pixels);
    free(host_colour_indices);
    host_pixels = 0;
    host_colour_indices = 0;
    SDL_Quit();
    host_shutting_down = 0;
}
