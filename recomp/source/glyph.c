/* Three-plane packed glyph drawing recovered from MAJIK.EXE. */

struct glyph_plane {
    int enabled;
    int width;
    int height;
    unsigned char far *bits;
};

#ifdef QMAJIK_C362_TRANSLATION_UNIT
struct glyph_scalar_slot {
    int value;
    char next_slot[8];
};

struct glyph_pointer_slot {
    unsigned char far *value;
    char next_slot[6];
};

#define glyph_styles (graphics_character_map)
#define glyph_plane_colors ((int near *)(char near *)&panel_width)
#define glyph_enabled_slots \
    ((struct glyph_scalar_slot near (*)[3])(graphics_resource_path + 5))
#define glyph_width_slots \
    ((struct glyph_scalar_slot near (*)[3])(graphics_resource_path + 7))
#define glyph_height_slots \
    ((struct glyph_scalar_slot near (*)[3])(graphics_resource_path + 9))
#define glyph_bits_slots \
    ((struct glyph_pointer_slot near (*)[3])(graphics_resource_path + 11))
#define glyph_display_mode display_mode
#define GLYPH_ENABLED(glyph, plane) \
    (glyph_enabled_slots[(glyph)][(plane)].value)
#define GLYPH_WIDTH(glyph, plane) \
    (glyph_width_slots[(glyph)][(plane)].value)
#define GLYPH_HEIGHT(glyph, plane) \
    (glyph_height_slots[(glyph)][(plane)].value)
#define GLYPH_BITS(glyph, plane) \
    (glyph_bits_slots[(glyph)][(plane)].value)
#else
unsigned char glyph_styles[256];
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

    glyph = glyph_styles[glyph];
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
