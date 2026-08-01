/* Interactive map-target cursor recovered from MAJIK.EXE. */

struct target_actor {
    char unused_00[0x2b];
    unsigned char first_coordinate;
    unsigned char second_coordinate;
};

struct map_runtime {
    char unused_000[0x0c];
    int viewport_rows;
    int viewport_columns;
    char unused_010[0x50];
    unsigned char cursor_glyph;
    char unused_061[0xaf];
    int viewport_pixels[2];
    int map_first_origin;
    int map_second_origin;
    char unused_118[0x23];
    unsigned char (far *map_glyph_buffer)[100];
};

struct target_timing {
    char unused_000[0x10];
    unsigned int first_cursor_delay;
    unsigned int second_cursor_delay;
    char unused_014[0x977];
    unsigned int first_glyph_scale;
    char unused_98d[0x16];
    unsigned int second_glyph_scale;
};

extern struct map_runtime map_runtime;
extern struct target_timing target_timing;

#define viewport_rows       map_runtime.viewport_rows
#define viewport_columns    map_runtime.viewport_columns
#define viewport_pixel_first map_runtime.viewport_pixels[0]
#define viewport_pixel_second map_runtime.viewport_pixels[1]
#define map_first_origin    map_runtime.map_first_origin
#define map_second_origin   map_runtime.map_second_origin
#define map_glyph_buffer    map_runtime.map_glyph_buffer
#define cursor_glyph        map_runtime.cursor_glyph
#define first_cursor_delay  target_timing.first_cursor_delay
#define second_cursor_delay target_timing.second_cursor_delay
#define first_glyph_scale   target_timing.first_glyph_scale
#define second_glyph_scale  target_timing.second_glyph_scale

char target_prompt[1];
char target_cursor_text[1];

extern void show_target_prompt(char far *text);
extern int target_is_visible(int second, int first);
extern void transfer_target_region(int first_pixel, int second_pixel,
                                   long viewport_pixels, int mode);
extern void draw_target_glyph(int mode, int first_pixel, int second_pixel,
                              char far *glyph);
extern void position_target_text(int first_pixel, int second_pixel);
extern void draw_target_text(int color, char far *glyph);
extern int target_input_ready(int mode);
extern int read_target_key(void);
extern int clamp_first_coordinate(int value);
extern int clamp_second_coordinate(int value);
extern int clamp_first_origin(int value);
extern int clamp_second_origin(int value);
extern void redraw_target_map(int first_origin, int second_origin, int mode);

int pick_map_target(struct target_actor far *actor,
                    int far *first, int far *second)
{
    int saved_first_origin;
    int saved_second_origin;
    register unsigned int delay;
    register int key;

    *first = actor->first_coordinate;
    *second = actor->second_coordinate;
    show_target_prompt(target_prompt);

    for (;;) {
        if (target_is_visible(*first, *second) != 0) {
            transfer_target_region(
                (*first - map_first_origin + 1) * first_glyph_scale,
                (*second - map_second_origin + 1) * second_glyph_scale,
                *((long far *)&viewport_pixel_first), 0);
            draw_target_glyph(
                0,
                (*first - map_first_origin + 1) * first_glyph_scale,
                (*second - map_second_origin + 1) * second_glyph_scale,
                target_cursor_text);

            for (delay = 0; delay < first_cursor_delay; ++delay)
                ;

            transfer_target_region(
                (*first - map_first_origin + 1) * first_glyph_scale,
                (*second - map_second_origin + 1) * second_glyph_scale,
                *((long far *)&viewport_pixel_first), 0);

            if ((cursor_glyph =
                    map_glyph_buffer[*first][*second * 2]) != ' ') {
                position_target_text(
                    (*first - map_first_origin + 1) * first_glyph_scale,
                    (*second - map_second_origin + 1) * second_glyph_scale);
                draw_target_text(0, &cursor_glyph);
            }

            for (delay = 0; delay < second_cursor_delay; ++delay)
                ;
        }

        if (target_input_ready(1) == 0)
            continue;

        key = read_target_key();
        saved_first_origin = map_first_origin;
        saved_second_origin = map_second_origin;

        switch (key) {
        case 0x0d:
        case 0x2e:
        case 0x153:
            return 1;

        case 0x1b:
            *first = actor->first_coordinate;
            *second = actor->second_coordinate;
            return 0;

        case 0x147:
            if (*first > map_first_origin) {
                --*first;
            } else {
                --*first;
                *first = *first < 0 ? 0 : *first;
                --map_first_origin;
                map_first_origin = clamp_first_coordinate(map_first_origin);
            }
            if (*second > map_second_origin) {
                --*second;
            } else {
                --*second;
                *second = *second < 0 ? 0 : *second;
                --map_second_origin;
                map_second_origin =
                    clamp_second_coordinate(map_second_origin);
            }
            break;

        case 0x14f:
            if (*first > map_first_origin) {
                --*first;
            } else {
                --*first;
                *first = *first < 0 ? 0 : *first;
                --map_first_origin;
                map_first_origin = clamp_first_coordinate(map_first_origin);
            }
            if (*second < map_second_origin + viewport_rows - 1) {
                ++*second;
                *second = clamp_second_coordinate(*second);
            } else {
                ++*second;
                *second = clamp_second_coordinate(*second);
                ++map_second_origin;
                map_second_origin = clamp_second_origin(map_second_origin);
            }
            break;

        case 0x149:
            if (*first < map_first_origin + viewport_columns - 1) {
                ++*first;
                *first = clamp_first_coordinate(*first);
            } else {
                ++*first;
                *first = clamp_first_coordinate(*first);
                ++map_first_origin;
                map_first_origin = clamp_first_origin(map_first_origin);
            }
            if (*second > map_second_origin) {
                --*second;
            } else {
                --*second;
                *second = clamp_second_coordinate(*second);
                --map_second_origin;
                map_second_origin = clamp_second_origin(map_second_origin);
            }
            break;

        case 0x151:
            if (*first < map_first_origin + viewport_columns - 1) {
                ++*first;
                *first = clamp_first_coordinate(*first);
            } else {
                ++*first;
                *first = clamp_first_coordinate(*first);
                ++map_first_origin;
                map_first_origin = clamp_first_origin(map_first_origin);
            }
            if (*second < map_second_origin + viewport_rows - 1) {
                ++*second;
                *second = clamp_second_coordinate(*second);
            } else {
                ++*second;
                *second = clamp_second_coordinate(*second);
                ++map_second_origin;
                map_second_origin = clamp_second_origin(map_second_origin);
            }
            break;

        case 0x14b:
            if (*first > map_first_origin) {
                --*first;
            } else {
                --*first;
                *first = clamp_first_coordinate(*first);
                --map_first_origin;
                map_first_origin = clamp_first_origin(map_first_origin);
            }
            break;

        case 0x14d:
            if (*first < map_first_origin + viewport_columns - 1) {
                ++*first;
                *first = clamp_first_coordinate(*first);
            } else {
                ++*first;
                *first = clamp_first_coordinate(*first);
                ++map_first_origin;
                map_first_origin = clamp_first_origin(map_first_origin);
            }
            break;

        case 0x148:
            if (*second > map_second_origin) {
                --*second;
            } else {
                --*second;
                *second = clamp_second_coordinate(*second);
                --map_second_origin;
                map_second_origin = clamp_second_origin(map_second_origin);
            }
            break;

        case 0x150:
            if (*second < map_second_origin + viewport_rows - 1) {
                ++*second;
                *second = clamp_second_coordinate(*second);
            } else {
                ++*second;
                *second = clamp_second_coordinate(*second);
                ++map_second_origin;
                map_second_origin = clamp_second_origin(map_second_origin);
            }
            break;
        }

        if (map_first_origin != saved_first_origin ||
            map_second_origin != saved_second_origin)
            redraw_target_map(map_first_origin, map_second_origin, 0);

        if (key == 0x0d || key == 0x1b || key == 0x2e)
            return 0;
    }
}
