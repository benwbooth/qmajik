#ifndef QMAJIK_DISPLAY_TYPES_H
#define QMAJIK_DISPLAY_TYPES_H

#include "qconst.h"

enum qmajik_display_layout {
    QMAJIK_DISPLAY_PANEL_GAP_OFFSET = 14,
    QMAJIK_DISPLAY_WORD_BYTES = 2,
    QMAJIK_DISPLAY_PRE_VIDEO_TAIL_BYTES =
        QMAJIK_DISPLAY_SETUP_PREFIX_BYTES -
        QMAJIK_DISPLAY_PANEL_GAP_OFFSET - QMAJIK_DISPLAY_WORD_BYTES,
    QMAJIK_DISPLAY_TILE_IMAGE_COUNT = 6,
    QMAJIK_DISPLAY_REGION_FIELD_BYTES = 6,
    QMAJIK_DISPLAY_PEN_SPARE_BYTES = 2,
    QMAJIK_DISPLAY_COLOUR_TRANSITION_BYTES = 2,
    QMAJIK_DISPLAY_BETWEEN_STEP_BYTES = 4,
    QMAJIK_DISPLAY_TRAILING_BYTES = 6
};

/* Ten-byte packed monochrome bitmap used by both the picture loader and
   the glyph renderer.  A zero byte_count also disables the plane. */
typedef struct qmajik_packed_bitmap {
    int byte_count;
    int width;
    int height;
    unsigned char far *bits;
} qmajik_packed_bitmap;

/* Canonical view of the display-driver block, anchored 2,417 bytes
   before video_class. */
typedef struct qmajik_display_runtime {
    unsigned char before_panel_gap[QMAJIK_DISPLAY_PANEL_GAP_OFFSET];
    int panel_gap;
    unsigned char before_video_class[QMAJIK_DISPLAY_PRE_VIDEO_TAIL_BYTES];
    int video_class;
    void far *tile_images[QMAJIK_DISPLAY_TILE_IMAGE_COUNT];
    unsigned int cell_width;
    unsigned char region_fields[QMAJIK_DISPLAY_REGION_FIELD_BYTES];
    int message_x;
    int character_width;
    unsigned char pen_spares[QMAJIK_DISPLAY_PEN_SPARE_BYTES];
    int effect_glyph_colour;
    int deep_border_colour;
    int text_colour;
    unsigned char colour_transition[
        QMAJIK_DISPLAY_COLOUR_TRANSITION_BYTES];
    int inner_border_colour;
    unsigned int cell_height;
    unsigned char between_steps[QMAJIK_DISPLAY_BETWEEN_STEP_BYTES];
    int character_height;
    int run_limit;
    int accent_border_colour;
    unsigned char trailing[QMAJIK_DISPLAY_TRAILING_BYTES];
} qmajik_display_runtime;

#endif
