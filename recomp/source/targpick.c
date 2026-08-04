#include "gstate.h"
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

extern unsigned char display_mode;
extern unsigned int option_flash_rate;
extern int option_dwell_rate;
#define map_runtime (*(struct map_runtime far *)QMAJIK_GAME_DATA_BASE)

#define viewport_rows       map_runtime.viewport_rows
#define viewport_columns    map_runtime.viewport_columns
#define viewport_pixel_first map_runtime.viewport_pixels[0]
#define viewport_pixel_second map_runtime.viewport_pixels[1]
#define map_first_origin    map_runtime.map_first_origin
#define map_second_origin   map_runtime.map_second_origin
#define map_glyph_buffer    map_runtime.map_glyph_buffer
#define cursor_glyph        map_runtime.cursor_glyph
#define first_cursor_delay  option_flash_rate
#define second_cursor_delay option_dwell_rate
#define first_glyph_scale   (*(unsigned int far *)(&display_mode + 26U))
#define second_glyph_scale  (*(unsigned int far *)(&display_mode + 50U))

#ifdef QMAJIK_NATIVE_DATA_C1BBC
#define target_prompt ((char near *)&nd007 + 136)
#define target_cursor_text ((char near *)&nd007 + 177)
#else
char target_prompt[] = "arrows to pick, Enter to select or <esc>";
char target_cursor_text[] = "+";
#endif

extern int write_message_line(char far *text);
extern int position_is_in_view(int second, int first);
extern void putimage(int first_pixel, int second_pixel,
                     long viewport_pixels, int mode);
extern void draw_game_text_at(int mode, int first_pixel, int second_pixel,
                              char far *glyph);
extern void moveto(int first_pixel, int second_pixel);
extern void draw_game_text(int color, char far *glyph);
extern int bioskey(int mode);
extern unsigned int read_key_code(void);
extern int clamp_map_row(int value);
extern int clamp_map_column(int value);
extern int clamp_panel_column(int value);
extern int clamp_panel_row(int value);
extern void redraw_map_viewport(int first_origin, int second_origin, int mode);

int pick_map_target(struct target_actor far *actor,
                    int far *first, int far *second)
{
    int saved_first_origin;
    int saved_second_origin;
    register unsigned int delay;
    register int key;

    *first = actor->first_coordinate;
    *second = actor->second_coordinate;
    write_message_line(target_prompt);

    for (;;) {
        if (position_is_in_view(*first, *second) != 0) {
            putimage(
                (*first - map_first_origin + 1) * first_glyph_scale,
                (*second - map_second_origin + 1) * second_glyph_scale,
                *((long far *)&viewport_pixel_first), 0);
            draw_game_text_at(
                0,
                (*first - map_first_origin + 1) * first_glyph_scale,
                (*second - map_second_origin + 1) * second_glyph_scale,
                target_cursor_text);

            for (delay = 0; delay < first_cursor_delay; ++delay)
                ;

            putimage(
                (*first - map_first_origin + 1) * first_glyph_scale,
                (*second - map_second_origin + 1) * second_glyph_scale,
                *((long far *)&viewport_pixel_first), 0);

            if ((cursor_glyph =
                    map_glyph_buffer[*first][*second * 2]) != ' ') {
                moveto(
                    (*first - map_first_origin + 1) * first_glyph_scale,
                    (*second - map_second_origin + 1) * second_glyph_scale);
                draw_game_text(0, &cursor_glyph);
            }

            for (delay = 0; delay < second_cursor_delay; ++delay)
                ;
        }

        if (bioskey(1) == 0)
            continue;

        key = read_key_code();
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
                map_first_origin = clamp_map_row(map_first_origin);
            }
            if (*second > map_second_origin) {
                --*second;
            } else {
                --*second;
                *second = *second < 0 ? 0 : *second;
                --map_second_origin;
                map_second_origin =
                    clamp_map_column(map_second_origin);
            }
            break;

        case 0x14f:
            if (*first > map_first_origin) {
                --*first;
            } else {
                --*first;
                *first = *first < 0 ? 0 : *first;
                --map_first_origin;
                map_first_origin = clamp_map_row(map_first_origin);
            }
            if (*second < map_second_origin + viewport_rows - 1) {
                ++*second;
                *second = clamp_map_column(*second);
            } else {
                ++*second;
                *second = clamp_map_column(*second);
                ++map_second_origin;
                map_second_origin = clamp_panel_row(map_second_origin);
            }
            break;

        case 0x149:
            if (*first < map_first_origin + viewport_columns - 1) {
                ++*first;
                *first = clamp_map_row(*first);
            } else {
                ++*first;
                *first = clamp_map_row(*first);
                ++map_first_origin;
                map_first_origin = clamp_panel_column(map_first_origin);
            }
            if (*second > map_second_origin) {
                --*second;
            } else {
                --*second;
                *second = clamp_map_column(*second);
                --map_second_origin;
                map_second_origin = clamp_panel_row(map_second_origin);
            }
            break;

        case 0x151:
            if (*first < map_first_origin + viewport_columns - 1) {
                ++*first;
                *first = clamp_map_row(*first);
            } else {
                ++*first;
                *first = clamp_map_row(*first);
                ++map_first_origin;
                map_first_origin = clamp_panel_column(map_first_origin);
            }
            if (*second < map_second_origin + viewport_rows - 1) {
                ++*second;
                *second = clamp_map_column(*second);
            } else {
                ++*second;
                *second = clamp_map_column(*second);
                ++map_second_origin;
                map_second_origin = clamp_panel_row(map_second_origin);
            }
            break;

        case 0x14b:
            if (*first > map_first_origin) {
                --*first;
            } else {
                --*first;
                *first = clamp_map_row(*first);
                --map_first_origin;
                map_first_origin = clamp_panel_column(map_first_origin);
            }
            break;

        case 0x14d:
            if (*first < map_first_origin + viewport_columns - 1) {
                ++*first;
                *first = clamp_map_row(*first);
            } else {
                ++*first;
                *first = clamp_map_row(*first);
                ++map_first_origin;
                map_first_origin = clamp_panel_column(map_first_origin);
            }
            break;

        case 0x148:
            if (*second > map_second_origin) {
                --*second;
            } else {
                --*second;
                *second = clamp_map_column(*second);
                --map_second_origin;
                map_second_origin = clamp_panel_row(map_second_origin);
            }
            break;

        case 0x150:
            if (*second < map_second_origin + viewport_rows - 1) {
                ++*second;
                *second = clamp_map_column(*second);
            } else {
                ++*second;
                *second = clamp_map_column(*second);
                ++map_second_origin;
                map_second_origin = clamp_panel_row(map_second_origin);
            }
            break;
        }

        if (map_first_origin != saved_first_origin ||
            map_second_origin != saved_second_origin)
            redraw_map_viewport(map_first_origin, map_second_origin, 0);

        if (key == 0x0d || key == 0x1b || key == 0x2e)
            return 0;
    }
}
