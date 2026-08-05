/* Three-plane packed glyph drawing recovered from MAJIK.EXE. */

enum packed_glyph_layout {
    PACKED_GLYPH_LAYER_BYTES = 10,
    PACKED_GLYPH_SCALAR_TAIL_BYTES = 8,
    PACKED_GLYPH_POINTER_TAIL_BYTES = 6,
    PACKED_GLYPH_PLANE_COUNT = 3,
    PACKED_GLYPH_KIND_COUNT = 256,
    PACKED_GLYPH_ENABLED_OFFSET = 5,
    PACKED_GLYPH_WIDTH_OFFSET = 7,
    PACKED_GLYPH_HEIGHT_OFFSET = 9,
    PACKED_GLYPH_BITS_OFFSET = 11,
    PACKED_GLYPH_BITS_PER_BYTE = 8,
    PACKED_GLYPH_MONO_VIDEO_CLASS = 0
};

#define PACKED_GLYPH_HIGH_BIT_MASK 0x80
#define PACKED_GLYPH_ODD_BYTE_MASK 0x01

struct glyph_plane {
    int enabled;
    int width;
    int height;
    unsigned char far *bits;
};

#ifdef QMAJIK_DISPLAY_TRANSLATION_UNIT
/*
 * TU view of the glyph layer table (LAYER_TABLE, 0x51A79): three
 * ten-byte layers per glyph kind, anchored five bytes into the
 * tile-set name buffer in gfxinit.c.  Each slot struct picks one
 * word (or far pointer) out of a layer; rest_of_layer spans the
 * remainder of the ten-byte stride.  Layer fields: size at +0,
 * width at +2, height at +4, packed bits at +6.
 */
struct glyph_scalar_slot {
    int scalar;
    char rest_of_layer[PACKED_GLYPH_SCALAR_TAIL_BYTES];
};

struct glyph_pointer_slot {
    unsigned char far *bits;
    char rest_of_layer[PACKED_GLYPH_POINTER_TAIL_BYTES];
};

/* The per-character glyph remap (KIND_REMAP, 0x51964). */
#define glyph_kind_remap (graphics_character_map)
#define glyph_plane_colors ((int near *)(char near *)&glyph_primary_plane_colour)
#define glyph_enabled_slots \
    ((struct glyph_scalar_slot near (*)[PACKED_GLYPH_PLANE_COUNT]) \
         (tile_set_name + PACKED_GLYPH_ENABLED_OFFSET))
#define glyph_width_slots \
    ((struct glyph_scalar_slot near (*)[PACKED_GLYPH_PLANE_COUNT]) \
         (tile_set_name + PACKED_GLYPH_WIDTH_OFFSET))
#define glyph_height_slots \
    ((struct glyph_scalar_slot near (*)[PACKED_GLYPH_PLANE_COUNT]) \
         (tile_set_name + PACKED_GLYPH_HEIGHT_OFFSET))
#define glyph_bits_slots \
    ((struct glyph_pointer_slot near (*)[PACKED_GLYPH_PLANE_COUNT]) \
         (tile_set_name + PACKED_GLYPH_BITS_OFFSET))
/* Video class zero (CGA mono) draws only the first glyph plane. */
#define glyph_display_mode video_class
#define GLYPH_ENABLED(glyph, plane) \
    (glyph_enabled_slots[(glyph)][(plane)].scalar)
#define GLYPH_WIDTH(glyph, plane) \
    (glyph_width_slots[(glyph)][(plane)].scalar)
#define GLYPH_HEIGHT(glyph, plane) \
    (glyph_height_slots[(glyph)][(plane)].scalar)
#define GLYPH_BITS(glyph, plane) \
    (glyph_bits_slots[(glyph)][(plane)].bits)
#else
unsigned char glyph_kind_remap[PACKED_GLYPH_KIND_COUNT];
int glyph_plane_colors[PACKED_GLYPH_PLANE_COUNT];
struct glyph_plane
    glyph_planes[PACKED_GLYPH_KIND_COUNT][PACKED_GLYPH_PLANE_COUNT];
int glyph_display_mode;
#define GLYPH_ENABLED(glyph, plane) \
    (glyph_planes[(glyph)][(plane)].enabled)
#define GLYPH_WIDTH(glyph, plane) \
    (glyph_planes[(glyph)][(plane)].width)
#define GLYPH_HEIGHT(glyph, plane) \
    (glyph_planes[(glyph)][(plane)].height)
#define GLYPH_BITS(glyph, plane) \
    (glyph_planes[(glyph)][(plane)].bits)
#endif
extern void putpixel(int x, int y, int color);

/*
 * Draw one glyph at (current_x, y).  The character is first remapped
 * through glyph_kind_remap; each enabled plane is a 1-bit-per-pixel image
 * whose rows are padded to a word boundary, drawn pixel by pixel in
 * the plane's colour.  On video class 0 the first drawn plane ends it.
 */
int draw_packed_glyph(current_x, y, glyph)
register int current_x;
int y;
unsigned char glyph;
{
    int row;
    int bit_index;
    int byte_count;
    int row_active;
    int start_x;
    int original_y;
    int width;
    int height;
    int color;
    unsigned char mask;
    unsigned char far *bits;
    register int plane;

    glyph = glyph_kind_remap[glyph];
    original_y = y;

    for (plane = 0; plane < PACKED_GLYPH_PLANE_COUNT; ++plane) {
        if (GLYPH_ENABLED(glyph, plane) != 0) {
            color = glyph_plane_colors[plane];
            width = GLYPH_WIDTH(glyph, plane);
            height = GLYPH_HEIGHT(glyph, plane);
            start_x = current_x;
            bits = GLYPH_BITS(glyph, plane);

            for (row = 0; row < height; ++row) {
                row_active = 1;
                byte_count = 0;
                while (row_active != 0) {
                    ++byte_count;
                    if (*bits != 0) {
                        mask = PACKED_GLYPH_HIGH_BIT_MASK;
                        for (bit_index = 0;
                             bit_index < PACKED_GLYPH_BITS_PER_BYTE;
                             ++bit_index) {
                            if ((*bits & mask) != 0)
                                putpixel(current_x, y, color);
                            ++current_x;
                            if (current_x >= width + start_x) {
                                current_x = start_x;
                                ++y;
                                row_active = 0;
                                if ((byte_count &
                                     PACKED_GLYPH_ODD_BYTE_MASK) != 0)
                                    ++bits;
                                break;
                            }
                            mask = mask >> 1;
                        }
                        ++bits;
                    } else {
                        ++bits;
                        current_x += PACKED_GLYPH_BITS_PER_BYTE;
                        if (current_x >= width + start_x) {
                            current_x = start_x;
                            ++y;
                            row_active = 0;
                            if ((byte_count &
                                 PACKED_GLYPH_ODD_BYTE_MASK) != 0)
                                ++bits;
                            break;
                        }
                    }
                }
            }
            y = original_y;
            if (glyph_display_mode == PACKED_GLYPH_MONO_VIDEO_CLASS)
                return 0;
        }
    }
    return 0;
}
