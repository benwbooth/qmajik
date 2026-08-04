/* Three-plane packed glyph drawing recovered from MAJIK.EXE. */

struct glyph_plane {
    int enabled;
    int width;
    int height;
    unsigned char far *bits;
};

#ifdef QMAJIK_C362_TRANSLATION_UNIT
/*
 * TU view of the glyph layer table (LAYER_TABLE, 0x51A79): three
 * ten-byte layers per glyph kind, anchored five bytes into the
 * tile-set name buffer in gfxinit.c.  Each slot struct picks one
 * word (or far pointer) out of a layer; rest_of_layer spans the
 * remainder of the ten-byte stride.  Layer fields: size at +0,
 * width at +2, height at +4, packed bits at +6.
 */
struct glyph_scalar_slot {
    int value;
    char rest_of_layer[8];
};

struct glyph_pointer_slot {
    unsigned char far *value;
    char rest_of_layer[6];
};

/* The per-character glyph remap (KIND_REMAP, 0x51964). */
#define glyph_kind_remap (graphics_character_map)
#define glyph_plane_colors ((int near *)(char near *)&first_plane_colour)
#define glyph_enabled_slots \
    ((struct glyph_scalar_slot near (*)[3])(tile_set_name + 5))
#define glyph_width_slots \
    ((struct glyph_scalar_slot near (*)[3])(tile_set_name + 7))
#define glyph_height_slots \
    ((struct glyph_scalar_slot near (*)[3])(tile_set_name + 9))
#define glyph_bits_slots \
    ((struct glyph_pointer_slot near (*)[3])(tile_set_name + 11))
/* Video class zero (CGA mono) draws only the first glyph plane. */
#define glyph_display_mode video_class
#define GLYPH_ENABLED(glyph, plane) \
    (glyph_enabled_slots[(glyph)][(plane)].value)
#define GLYPH_WIDTH(glyph, plane) \
    (glyph_width_slots[(glyph)][(plane)].value)
#define GLYPH_HEIGHT(glyph, plane) \
    (glyph_height_slots[(glyph)][(plane)].value)
#define GLYPH_BITS(glyph, plane) \
    (glyph_bits_slots[(glyph)][(plane)].value)
#else
unsigned char glyph_kind_remap[256];
int glyph_plane_colors[3];
struct glyph_plane glyph_planes[256][3];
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

    for (plane = 0; plane < 3; ++plane) {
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
                        mask = 0x80;
                        for (bit_index = 0; bit_index < 8; ++bit_index) {
                            if ((*bits & mask) != 0)
                                putpixel(current_x, y, color);
                            ++current_x;
                            if (current_x >= width + start_x) {
                                current_x = start_x;
                                ++y;
                                row_active = 0;
                                if ((byte_count & 1) != 0)
                                    ++bits;
                                break;
                            }
                            mask = mask >> 1;
                        }
                        ++bits;
                    } else {
                        ++bits;
                        current_x += 8;
                        if (current_x >= width + start_x) {
                            current_x = start_x;
                            ++y;
                            row_active = 0;
                            if ((byte_count & 1) != 0)
                                ++bits;
                            break;
                        }
                    }
                }
            }
            y = original_y;
            if (glyph_display_mode == 0)
                return 0;
        }
    }
    return 0;
}
