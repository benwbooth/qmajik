#ifndef QMAJIK_MODERN
#define QMAJIK_MODERN
#endif
#define QMAJIK_MODERN_IMPLEMENTATION
#include "qmajik_modern.h"

#include <SDL3/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>
#include <time.h>

enum {
    QMAJIK_HOST_MAX_FILES = 32,
    QMAJIK_HOST_KEY_QUEUE = 64,
    QMAJIK_HOST_BGI_HEADER_BYTES = 4,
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
    QMAJIK_HOST_FONT_WIDTH = 5,
    QMAJIK_HOST_FONT_HEIGHT = 7,
    QMAJIK_HOST_PRESENT_INTERVAL_MS = 16,
    QMAJIK_HOST_PIXEL_PRESENT_BATCH = 256,
    /* Native structs retain the recovered fields but use host-sized
       pointers, so allocations need room for their widened views. */
    QMAJIK_HOST_ALLOCATION_SLOP = 32
};

#define QMAJIK_HOST_HIGH_WORD_MASK 0xffff0000UL

struct qmajik_host_viewport {
    qmajik_dos_int left;
    qmajik_dos_int top;
    qmajik_dos_int right;
    qmajik_dos_int bottom;
    qmajik_dos_int clip;
};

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
static int host_text_horizontal;
static int host_text_vertical;
static int host_text_scale_x;
static int host_text_scale_y;
static int host_text_style_scale;
static int host_view_left;
static int host_view_top;
static int host_view_right;
static int host_view_bottom;
static int host_keys[QMAJIK_HOST_KEY_QUEUE];
static int host_key_head;
static int host_key_tail;
static int host_automated_keys;
static const char *host_automated_input;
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
static unsigned host_audio_frequency;
static int host_audio_enabled;
static int host_clock_calls;
static unsigned long host_random_state = 1UL;
static Uint64 host_last_present;
static int host_frame_dirty;
static unsigned int host_pixel_operations;
static char host_driver_name[] = "EGAVGA";
static char host_graph_errors[96];

/* Native replacement for the contiguous DOS DGROUP data image. */
unsigned char qmajik_modern_game_data[65536];

static const Uint32 host_palette[16] = {
    0xff000000UL, 0xff0000aaUL, 0xff00aa00UL, 0xff00aaaaUL,
    0xffaa0000UL, 0xffaa00aaUL, 0xffaa5500UL, 0xffaaaaaaUL,
    0xff555555UL, 0xff5555ffUL, 0xff55ff55UL, 0xff55ffffUL,
    0xffff5555UL, 0xffff55ffUL, 0xffffff55UL, 0xffffffffUL
};

/* A compact 5x7 font.  The native build is intentionally readable and
   self-contained; the exact DOS BGI font remains on the checksum-preserved
   path and is not part of this host adapter. */
static const unsigned char host_font_alpha[26][7] = {
    {14, 17, 17, 31, 17, 17, 17}, {30, 17, 17, 30, 17, 17, 30},
    {14, 17, 16, 16, 16, 17, 14}, {30, 17, 17, 17, 17, 17, 30},
    {31, 16, 16, 30, 16, 16, 31}, {31, 16, 16, 30, 16, 16, 16},
    {14, 17, 16, 23, 17, 17, 15}, {17, 17, 17, 31, 17, 17, 17},
    {31, 4, 4, 4, 4, 4, 31}, {7, 2, 2, 2, 2, 18, 12},
    {17, 18, 20, 24, 20, 18, 17}, {16, 16, 16, 16, 16, 16, 31},
    {17, 27, 21, 21, 17, 17, 17}, {17, 25, 21, 19, 17, 17, 17},
    {14, 17, 17, 17, 17, 17, 14}, {30, 17, 17, 30, 16, 16, 16},
    {14, 17, 17, 17, 21, 18, 13}, {30, 17, 17, 30, 20, 18, 17},
    {15, 16, 16, 14, 1, 1, 30}, {31, 4, 4, 4, 4, 4, 4},
    {17, 17, 17, 17, 17, 17, 14}, {17, 17, 17, 17, 17, 10, 4},
    {17, 17, 17, 21, 21, 21, 10}, {17, 17, 10, 4, 10, 17, 17},
    {17, 17, 10, 4, 4, 4, 4}, {31, 1, 2, 4, 8, 16, 31}
};

static const unsigned char host_font_digits[10][7] = {
    {14, 17, 19, 21, 25, 17, 14}, {4, 12, 4, 4, 4, 4, 14},
    {14, 17, 1, 2, 4, 8, 31}, {30, 1, 1, 14, 1, 1, 30},
    {2, 6, 10, 18, 31, 2, 2}, {31, 16, 16, 30, 1, 1, 30},
    {6, 8, 16, 30, 17, 17, 14}, {31, 1, 2, 4, 8, 8, 8},
    {14, 17, 17, 14, 17, 17, 14}, {14, 17, 17, 15, 1, 2, 12}
};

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

static void host_put_image_pixel(int x, int y, int colour, int operation)
{
    int old_colour;

    old_colour = 0;
    if (host_colour_indices != 0 && x >= 0 && y >= 0 &&
        x < host_width && y < host_height)
        old_colour = host_colour_indices[y * host_width + x];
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
        SDL_SetRenderLogicalPresentation(
            host_renderer, width, height, SDL_LOGICAL_PRESENTATION_LETTERBOX);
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
    host_text_horizontal = 0;
    host_text_vertical = 0;
    host_text_scale_x = 1;
    host_text_scale_y = 1;
    host_text_style_scale = 1;
    host_view_left = 0;
    host_view_top = 0;
    host_view_right = host_width - 1;
    host_view_bottom = host_height - 1;
}

static int host_start(void)
{
    const char *automated_keys;

    if (host_started)
        return host_pixels != 0;
    host_started = 1;
    host_initialize_state();
    automated_keys = getenv("QMAJIK_AUTOMATED_KEYS");
    if (automated_keys != 0)
        host_automated_keys = atoi(automated_keys);
    host_automated_input = getenv("QMAJIK_AUTOMATED_INPUT");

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
    host_renderer = SDL_CreateRenderer(host_window, "gpu");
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

static int host_key_value(SDL_Keycode key)
{
    if (key >= SDLK_A && key <= SDLK_Z)
        return (int)('a' + key - SDLK_A);
    if (key >= SDLK_0 && key <= SDLK_9)
        return (int)('0' + key - SDLK_0);
    switch (key) {
    case SDLK_RETURN: return '\r';
    case SDLK_ESCAPE: return 27;
    case SDLK_BACKSPACE: return '\b';
    case SDLK_TAB: return '\t';
    case SDLK_SPACE: return ' ';
    case SDLK_MINUS: return '-';
    case SDLK_EQUALS: return '=';
    case SDLK_COMMA: return ',';
    case SDLK_PERIOD: return '.';
    case SDLK_SLASH: return '/';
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
            host_queue_key(27);
        else if (event.type == SDL_EVENT_KEY_DOWN &&
                 event.key.repeat == 0) {
            key = host_key_value(event.key.key);
            host_queue_key(key);
        }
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

static unsigned char host_font_row(int character, int row)
{
    if (character >= 'a' && character <= 'z')
        character -= 'a' - 'A';
    if (character >= 'A' && character <= 'Z')
        return host_font_alpha[character - 'A'][row];
    if (character >= '0' && character <= '9')
        return host_font_digits[character - '0'][row];
    if (character == '-')
        return row == 3 ? 14 : 0;
    if (character == '_')
        return row == 6 ? 31 : 0;
    if (character == '.')
        return row == 6 ? 4 : 0;
    if (character == ':')
        return (row == 2 || row == 5) ? 4 : 0;
    if (character == '!')
        return row < 6 ? 4 : 4;
    if (character == '?')
        return row == 0 ? 14 : row == 1 ? 17 : row == 2 ? 1 :
               row == 3 ? 2 : row == 4 ? 4 : row == 6 ? 4 : 0;
    return 0;
}

static void host_draw_char(int x, int y, int character)
{
    int row;
    int column;
    int dx;
    int dy;
    unsigned char bits;

    for (row = 0; row < QMAJIK_HOST_FONT_HEIGHT; ++row) {
        bits = host_font_row(character, row);
        for (column = 0; column < QMAJIK_HOST_FONT_WIDTH; ++column) {
            if ((bits & (1U << (QMAJIK_HOST_FONT_WIDTH - 1 - column))) != 0)
                for (dy = 0; dy < host_text_scale_y; ++dy)
                    for (dx = 0; dx < host_text_scale_x; ++dx)
                        host_put(x + column * host_text_scale_x + dx,
                                 y + row * host_text_scale_y + dy,
                                 host_current_colour);
        }
    }
}

static void host_draw_text(int x, int y, const char *text)
{
    int width;
    int index;
    int advance;

    if (text == 0)
        return;
    width = qmajik_host_textwidth(text);
    if (host_text_horizontal == 2)
        x -= width / 2;
    else if (host_text_horizontal == 1)
        x -= width;
    advance = (QMAJIK_HOST_FONT_WIDTH + 1) * host_text_scale_x;
    for (index = 0; text[index] != '\0'; ++index)
        host_draw_char(x + index * advance, y, (unsigned char)text[index]);
    host_current_x = x + width;
    host_current_y = y;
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

    dx = host_abs(right - left);
    dy = host_abs(bottom - top);
    sx = left < right ? 1 : -1;
    sy = top < bottom ? 1 : -1;
    error = dx - dy;
    thick = host_max(1, host_line_thickness);
    for (;;) {
        host_put(left, top, host_current_colour);
        if (thick > 1) {
            host_put(left + 1, top, host_current_colour);
            host_put(left, top + 1, host_current_colour);
        }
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
        host_put(x + point_x, y + point_y, host_current_colour);
        host_put(x + point_y, y + point_x, host_current_colour);
        host_put(x - point_y, y + point_x, host_current_colour);
        host_put(x - point_x, y + point_y, host_current_colour);
        host_put(x - point_x, y - point_y, host_current_colour);
        host_put(x - point_y, y - point_x, host_current_colour);
        host_put(x + point_y, y - point_x, host_current_colour);
        host_put(x + point_x, y - point_y, host_current_colour);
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
    host_maybe_present();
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
    (void)style;
    (void)pattern;
    host_line_thickness = thickness;
}

void qmajik_host_setwritemode(int mode)
{
    (void)mode;
}

void qmajik_host_settextjustify(int horizontal, int vertical)
{
    host_text_horizontal = horizontal;
    host_text_vertical = vertical;
}

void qmajik_host_settextstyle(int font, int direction, int char_size)
{
    (void)font;
    (void)direction;
    host_text_style_scale = char_size + 1;
    if (host_text_style_scale < 1)
        host_text_style_scale = 1;
    host_text_scale_x = host_text_style_scale;
    host_text_scale_y = host_text_style_scale;
}

void qmajik_host_setusercharsize(int x_numerator, int x_denominator,
                                 int y_numerator, int y_denominator)
{
    host_text_scale_x = x_denominator > 0
        ? host_max(1, (x_numerator + x_denominator - 1) / x_denominator)
        : 1;
    host_text_scale_y = y_denominator > 0
        ? host_max(1, (y_numerator + y_denominator - 1) / y_denominator)
        : 1;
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
    return QMAJIK_HOST_FONT_HEIGHT * host_text_scale_y + host_text_scale_y;
}

int qmajik_host_textwidth(const char *text)
{
    if (text == 0)
        return 0;
    return (int)strlen(text) * (QMAJIK_HOST_FONT_WIDTH + 1) *
           host_text_scale_x;
}

void qmajik_host_outtext(const char *text)
{
    host_draw_text(host_current_x, host_current_y, text);
    host_maybe_present();
}

void qmajik_host_outtextxy(int x, int y, const char *text)
{
    host_draw_text(x, y, text);
    host_maybe_present();
}

void qmajik_host_putpixel(int x, int y, int color)
{
    host_put(x, y, color);
    host_current_x = x;
    host_current_y = y;
    ++host_pixel_operations;
    if (host_pixel_operations % QMAJIK_HOST_PIXEL_PRESENT_BATCH == 0)
        host_maybe_present();
}

void qmajik_host_rectangle(int left, int top, int right, int bottom)
{
    host_draw_line(left, top, right, top);
    host_draw_line(right, top, right, bottom);
    host_draw_line(right, bottom, left, bottom);
    host_draw_line(left, bottom, left, top);
    host_maybe_present();
}

void qmajik_host_line(int left, int top, int right, int bottom)
{
    host_draw_line(left, top, right, bottom);
    host_current_x = right;
    host_current_y = bottom;
    host_maybe_present();
}

void qmajik_host_circle(int x, int y, int radius)
{
    host_draw_circle(x, y, radius);
    host_maybe_present();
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

static void host_store_word(unsigned char *bytes, unsigned value)
{
    bytes[0] = (unsigned char)(value & 0xffU);
    bytes[1] = (unsigned char)((value >> 8) & 0xffU);
}

static unsigned host_load_word(const unsigned char *bytes)
{
    return (unsigned)bytes[0] | ((unsigned)bytes[1] << 8);
}

void qmajik_host_getimage(int left, int top, int right, int bottom,
                          void *image)
{
    unsigned char *bytes;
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
    width = right - left;
    height = bottom - top;
    if (width == 0)
        width = 1;
    if (height == 0)
        height = 1;
    bytes = (unsigned char *)image;
    host_store_word(bytes, (unsigned)(width - 1));
    host_store_word(bytes + 2, (unsigned)(height - 1));
    plane_bytes = (width + 7) / 8;
    memset(bytes + QMAJIK_HOST_BGI_HEADER_BYTES, 0,
           (size_t)height * (size_t)plane_bytes *
               QMAJIK_HOST_BGI_PLANES);
    for (y = 0; y < height; ++y) {
        row_offset = QMAJIK_HOST_BGI_HEADER_BYTES +
                     y * plane_bytes * QMAJIK_HOST_BGI_PLANES;
        for (x = 0; x < width; ++x) {
            colour = 0;
            if (host_colour_indices != 0 &&
                left + x >= 0 && left + x < host_width &&
                top + y >= 0 && top + y < host_height)
                colour = host_colour_indices[
                    (top + y) * host_width + left + x];
            bit = 7 - (x & 7);
            for (plane = 0; plane < QMAJIK_HOST_BGI_PLANES; ++plane)
                if ((colour & (1 << plane)) != 0)
                    bytes[row_offset + plane * plane_bytes +
                          (x >> 3)] |= (unsigned char)(1U << bit);
        }
    }
}

int qmajik_host_putimage(int left, int top, ...)
{
    va_list arguments;
    void *image;
    unsigned long image_value;
    int operation;
    int segment;
    unsigned char *bytes;
    int width;
    int height;
    int x;
    int y;
    int plane;
    int plane_bytes;
    int colour;
    int bit;
    int row_offset;

    va_start(arguments, top);
    image = va_arg(arguments, void *);
    image_value = (unsigned long)image;
    if ((image_value & QMAJIK_HOST_HIGH_WORD_MASK) == 0UL ||
        (image_value & QMAJIK_HOST_HIGH_WORD_MASK) ==
            QMAJIK_HOST_HIGH_WORD_MASK) {
        /* Some recovered call sites push a Turbo far pointer as its offset
           and segment words.  On the i686 ABI those are the low and high
           halves of the same native 32-bit pointer. */
        segment = va_arg(arguments, int);
        operation = va_arg(arguments, int);
        image_value = ((unsigned long)(unsigned short)segment << 16) |
                      (unsigned long)(unsigned short)image_value;
        image = (void *)image_value;
    } else {
        operation = va_arg(arguments, int);
    }
    va_end(arguments);
    if (image == 0)
        return 0;
    bytes = (unsigned char *)image;
    /* Turbo BGI stores inclusive X/Y extents followed by one scanline
       from each of the four EGA planes.  Screen captures above use the
       same representation as the records loaded from VGATERR. */
    width = (int)host_load_word(bytes) + 1;
    height = (int)host_load_word(bytes + 2) + 1;
    plane_bytes = (width + 7) / 8;
    for (y = 0; y < height; ++y) {
        row_offset = QMAJIK_HOST_BGI_HEADER_BYTES +
                     y * plane_bytes * QMAJIK_HOST_BGI_PLANES;
        for (x = 0; x < width; ++x) {
            colour = 0;
            bit = 7 - (x & 7);
            for (plane = 0; plane < QMAJIK_HOST_BGI_PLANES; ++plane)
                if (bytes[row_offset + plane * plane_bytes +
                          (x >> 3)] & (1U << bit))
                    colour |= 1 << plane;
            host_put_image_pixel(left + x, top + y, colour, operation);
        }
    }
    host_current_x = left;
    host_current_y = top;
    host_maybe_present();
    return 0;
}

int qmajik_host_bioskey(int command)
{
    int key;

    host_pump();
    if (command != 0) {
        if (host_automated_input != 0 && *host_automated_input != '\0')
            return 1;
        if (host_automated_keys > 0)
            return 1;
        if (host_key_head != host_key_tail)
            return 1;
        /* DOS cursor animation used calibrated busy loops.  Yield briefly on
           a native host so an idle player turn does not consume a core.  The
           same poll is also the final flush point for a frame drawn faster
           than the presentation interval, such as the three-part title. */
        host_maybe_present();
        SDL_Delay(1);
        return 0;
    }
    if (host_automated_input != 0 && *host_automated_input != '\0')
        return (unsigned char)*host_automated_input++;
    if (host_automated_keys > 0) {
        --host_automated_keys;
        return ' ';
    }
    key = qmajik_host_getch();
    return key;
}

int qmajik_host_getch(void)
{
    int key;

    if (host_automated_input != 0 && *host_automated_input != '\0')
        return (unsigned char)*host_automated_input++;
    if (host_automated_keys > 0) {
        --host_automated_keys;
        return ' ';
    }
    for (;;) {
        host_pump();
        key = host_pop_key();
        if (key != 0)
            return key;
        qmajik_host_present();
        SDL_Delay(10);
    }
}

int qmajik_host_kbhit(void)
{
    host_pump();
    return host_key_head == host_key_tail ? 0 : 1;
}

void qmajik_host_delay(unsigned milliseconds)
{
    qmajik_host_present();
    SDL_Delay(milliseconds);
    host_pump();
}

int qmajik_host_audio_available(void)
{
    /* PC-speaker synthesis has no SDL backend yet.  Let the recovered game
       bypass its CPU-bound tone sequencer instead of silently spending
       seconds generating frequency changes that cannot be heard. */
    return 0;
}

void qmajik_host_sound(unsigned frequency)
{
    /* The recovered PC-speaker effects can issue hundreds of thousands of
       tone changes while polling for a key.  SDL3 audio is not wired up yet,
       so retain the speaker state without doing host work for every tone. */
    host_audio_frequency = frequency;
    host_audio_enabled = frequency != 0;
}

void qmajik_host_nosound(void)
{
    host_audio_enabled = 0;
    host_audio_frequency = 0;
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

    for (index = 0; index < QMAJIK_HOST_MAX_FILES; ++index)
        if (host_files[index] != 0) {
            fclose(host_files[index]);
            host_files[index] = 0;
        }
    if (host_texture != 0)
        SDL_DestroyTexture(host_texture);
    if (host_renderer != 0)
        SDL_DestroyRenderer(host_renderer);
    if (host_window != 0)
        SDL_DestroyWindow(host_window);
    host_texture = 0;
    host_renderer = 0;
    host_window = 0;
    host_started = 0;
    free(host_pixels);
    free(host_colour_indices);
    host_pixels = 0;
    host_colour_indices = 0;
    SDL_Quit();
}
