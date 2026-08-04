#include "gstate.h"
/* Text and map-symbol drawing dispatcher recovered from MAJIK.EXE. */

extern int getx(void);
extern int gety(void);
extern void putimage(int x, int y, void far *bitmap, int mode);
extern void setcolor(int color);
extern void outtext(char far *text);
extern void outtextxy(int x, int y, char far *text);
/* Keep the historical non-prototype call so the character is int-promoted. */
extern int draw_packed_glyph();
#define map_code_word (*(int far *)(QMAJIK_GAME_DATA_BASE + 10U))

#ifdef QMAJIK_TEXT_TRANSLATION_UNIT
extern void far * near startup_images[6];
extern int near text_colour;
#define map_code_images startup_images
#define special_map_image startup_images[5]
#define graphics_text_color text_colour
#else
void far *map_code_images[5];
void far *special_map_image;
int graphics_text_color;
#endif

int draw_game_text(int color, char far *text)
{
    char code;
    unsigned char image;

    if (color == graphics_text_color)
        goto render_text;

    code = *text;
    if (code == (char)0xfa || code == (char)0xf2 ||
        code == (char)0xf3 || code == (char)0xf4 ||
        code == (char)0xf5) {
        switch (map_code_word) {
        case 0xf2:
            image = 0;
            break;
        case 0xf3:
            image = 1;
            break;
        case 0xf4:
            image = 2;
            break;
        case 0xf5:
            image = 3;
            break;
        default:
            image = 4;
            break;
        }
        putimage(getx(), gety(), map_code_images[image], 0);
    } else if (code == (char)0xdb) {
        putimage(getx(), gety(), special_map_image, 0);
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

int draw_game_text_at(int color, int x, int y, char far *text)
{
    char code;
    unsigned char image;

    if (color == graphics_text_color)
        goto render_text;

    code = *text;
    if (code == (char)0xfa || code == (char)0xf2 ||
        code == (char)0xf3 || code == (char)0xf4 ||
        code == (char)0xf5) {
        switch (map_code_word) {
        case 0xf2:
            image = 0;
            break;
        case 0xf3:
            image = 1;
            break;
        case 0xf4:
            image = 2;
            break;
        case 0xf5:
            image = 3;
            break;
        default:
            image = 4;
            break;
        }
        putimage(x, y, map_code_images[image], 0);
    } else if (code == (char)0xdb) {
        putimage(x, y, special_map_image, 0);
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
