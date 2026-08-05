#include "qapi.h"
#include "gstate.h"
/* Text and map-symbol drawing dispatcher recovered from MAJIK.EXE. */

#ifndef __clang__
extern int getx(void);
#endif
#ifndef __clang__
extern int gety(void);
#endif
#ifndef __clang__
extern void putimage(int x, int y, void far *bitmap, int mode);
#endif
#ifndef __clang__
extern void setcolor(int color);
#endif
#ifndef __clang__
extern void outtext(char far *text);
#endif
#ifndef __clang__
extern void outtextxy(int x, int y, char far *text);
#endif
/* Keep the historical non-prototype call so the character is int-promoted. */
#ifndef __clang__
extern int draw_packed_glyph();
#endif

enum map_text_glyph {
    MAP_TEXT_RUBBLE_GLYPH = 250,
    MAP_TEXT_RUBBLE_VARIANT_ONE = 242,
    MAP_TEXT_RUBBLE_VARIANT_TWO = 243,
    MAP_TEXT_RUBBLE_VARIANT_THREE = 244,
    MAP_TEXT_RUBBLE_VARIANT_FOUR = 245,
    MAP_TEXT_WALL_GLYPH = 219,
    MAP_TEXT_RUBBLE_TILE_COUNT = 5,
    MAP_TEXT_WALL_TILE_INDEX = 5
};

enum map_text_draw_rule {
    MAP_TEXT_FIRST_TILE_INDEX = 0,
    MAP_TEXT_SECOND_TILE_INDEX = 1,
    MAP_TEXT_THIRD_TILE_INDEX = 2,
    MAP_TEXT_FOURTH_TILE_INDEX = 3,
    MAP_TEXT_DEFAULT_TILE_INDEX = 4,
    MAP_TEXT_COPY_IMAGE_MODE = 0
};

/* The chosen rubble glyph as a word (CHOSEN_RUBBLE, GAME_DATA+0x0a,
   flat 0x4057A); it picks which rubble tile stands in for 0xfa. */
#define chosen_rubble_word (*(int far *)(QMAJIK_GAME_DATA_BASE + 10U))

#ifdef QMAJIK_TEXT_TRANSLATION_UNIT
extern void far * near tile_images[MAP_TEXT_RUBBLE_TILE_COUNT + 1];
extern int near text_colour;
#define rubble_tiles tile_images
#define wall_tile tile_images[MAP_TEXT_WALL_TILE_INDEX]
#define graphics_text_color text_colour
#else
void far *rubble_tiles[MAP_TEXT_RUBBLE_TILE_COUNT];
void far *wall_tile;
int graphics_text_color;
#endif

/*
 * Draw a string at the current pen position.  A colour equal to the
 * text colour means ordinary BGI text; any other colour marks a map
 * symbol: the rubble characters (0xfa, 0xf2..0xf5) become the tile
 * the chosen-rubble word selects, 0xdb the wall tile, and anything
 * else a packed glyph.
 */
int draw_game_text(int color, char far *text)
{
    char code;
    unsigned char tile_index;

    if (color == graphics_text_color)
        goto render_text;

    code = *text;
    if (code == (char)MAP_TEXT_RUBBLE_GLYPH ||
        code == (char)MAP_TEXT_RUBBLE_VARIANT_ONE ||
        code == (char)MAP_TEXT_RUBBLE_VARIANT_TWO ||
        code == (char)MAP_TEXT_RUBBLE_VARIANT_THREE ||
        code == (char)MAP_TEXT_RUBBLE_VARIANT_FOUR) {
        switch (chosen_rubble_word) {
        case MAP_TEXT_RUBBLE_VARIANT_ONE:
            tile_index = MAP_TEXT_FIRST_TILE_INDEX;
            break;
        case MAP_TEXT_RUBBLE_VARIANT_TWO:
            tile_index = MAP_TEXT_SECOND_TILE_INDEX;
            break;
        case MAP_TEXT_RUBBLE_VARIANT_THREE:
            tile_index = MAP_TEXT_THIRD_TILE_INDEX;
            break;
        case MAP_TEXT_RUBBLE_VARIANT_FOUR:
            tile_index = MAP_TEXT_FOURTH_TILE_INDEX;
            break;
        default:
            tile_index = MAP_TEXT_DEFAULT_TILE_INDEX;
            break;
        }
        putimage(getx(), gety(), rubble_tiles[tile_index],
                 MAP_TEXT_COPY_IMAGE_MODE);
    } else if (code == (char)MAP_TEXT_WALL_GLYPH) {
        putimage(getx(), gety(), wall_tile, MAP_TEXT_COPY_IMAGE_MODE);
    } else {
        draw_packed_glyph(getx(), gety(), (unsigned char)code);
    }
    goto finished;

render_text:
    setcolor(color);
    outtext(text);

finished:
    return 0;
}

/* The same dispatch as draw_game_text, at an explicit position. */
int draw_game_text_at(int color, int x, int y, char far *text)
{
    char code;
    unsigned char tile_index;

    if (color == graphics_text_color)
        goto render_text;

    code = *text;
    if (code == (char)MAP_TEXT_RUBBLE_GLYPH ||
        code == (char)MAP_TEXT_RUBBLE_VARIANT_ONE ||
        code == (char)MAP_TEXT_RUBBLE_VARIANT_TWO ||
        code == (char)MAP_TEXT_RUBBLE_VARIANT_THREE ||
        code == (char)MAP_TEXT_RUBBLE_VARIANT_FOUR) {
        switch (chosen_rubble_word) {
        case MAP_TEXT_RUBBLE_VARIANT_ONE:
            tile_index = MAP_TEXT_FIRST_TILE_INDEX;
            break;
        case MAP_TEXT_RUBBLE_VARIANT_TWO:
            tile_index = MAP_TEXT_SECOND_TILE_INDEX;
            break;
        case MAP_TEXT_RUBBLE_VARIANT_THREE:
            tile_index = MAP_TEXT_THIRD_TILE_INDEX;
            break;
        case MAP_TEXT_RUBBLE_VARIANT_FOUR:
            tile_index = MAP_TEXT_FOURTH_TILE_INDEX;
            break;
        default:
            tile_index = MAP_TEXT_DEFAULT_TILE_INDEX;
            break;
        }
        putimage(x, y, rubble_tiles[tile_index], MAP_TEXT_COPY_IMAGE_MODE);
    } else if (code == (char)MAP_TEXT_WALL_GLYPH) {
        putimage(x, y, wall_tile, MAP_TEXT_COPY_IMAGE_MODE);
    } else {
        draw_packed_glyph(x, y, (unsigned char)code);
    }
    goto finished;

render_text:
    setcolor(color);
    outtextxy(x, y, text);

finished:
    return 0;
}
