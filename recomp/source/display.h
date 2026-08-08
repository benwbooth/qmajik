#ifndef QMAJIK_DISPLAY_TYPES_H
#define QMAJIK_DISPLAY_TYPES_H

#include "qconst.h"

/* Ten-byte packed monochrome bitmap used by both the picture loader and
   the glyph renderer.  A zero byte_count also disables the plane. */
typedef struct qmajik_packed_bitmap {
    int byte_count;
    int width;
    int height;
    unsigned char far *bits;
} qmajik_packed_bitmap;

/* The one-character measurement samples deliberately share storage with
   their full display strings, as they did in the DOS data segment. */
typedef struct qmajik_cga_driver_text_parts {
    char prefix[2];
    char width_sample[2];
} qmajik_cga_driver_text_parts;

typedef union qmajik_cga_driver_text {
    char full[4];
    qmajik_cga_driver_text_parts parts;
} qmajik_cga_driver_text;

typedef struct qmajik_continue_text_parts {
    char prefix[22];
    char height_sample[2];
} qmajik_continue_text_parts;

typedef union qmajik_continue_text {
    char full[24];
    qmajik_continue_text_parts parts;
} qmajik_continue_text;

/* Semantic fields of the active display driver.  They remain separate
   globals so Turbo C keeps the original data order. */
extern int message_line_limit;
extern int panel_gap;
extern int option_scroll_early;
extern int video_class;
extern int step_across;
extern int region_squares;
extern int message_x;
extern int character_pixel_width;
extern int effect_glyph_colour;
extern int deep_border_colour;
extern int text_colour;
extern int inner_border_colour;
extern int step_down;
extern int char_height;
extern int run_limit;
extern int accent_border_colour;

#endif
