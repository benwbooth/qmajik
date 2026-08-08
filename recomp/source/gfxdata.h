#ifndef QMAJIK_GRAPHICS_RUNTIME_DATA_H
#define QMAJIK_GRAPHICS_RUNTIME_DATA_H

#include "display.h"

extern int near video_class;
extern unsigned char graphics_character_map[];
extern char tile_set_name[];
extern qmajik_packed_bitmap picture_records[][3];
extern int glyph_plane_colours[];
extern char picture_name_format[];
extern qmajik_cga_driver_text cga_driver_text;
extern qmajik_continue_text title_continue_text;

#endif
