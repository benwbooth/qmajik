#include "qapi.h"
/* Layered viewport-border drawing recovered from MAJIK.EXE. */

struct viewport_type {
    int left;
    int top;
    int right;
    int bottom;
    int clip;
};

#ifdef QMAJIK_TEXT_TRANSLATION_UNIT
extern int near text_colour;
extern int near inner_border_colour;
extern int near accent_border_colour;
extern int near deep_border_colour;
extern int near video_class;
/* The four border colours live in the presentation context:
   TEXT/OUTER_COLOUR 0x522DD, SECOND_COLOUR 0x522E1, THIRD_COLOUR
   0x522ED, INNER_COLOUR 0x522DB. */
#define outer_border_color text_colour
#define inner_border_color inner_border_colour
#define accent_border_color accent_border_colour
#define deep_border_color deep_border_colour
#else
int outer_border_color;
int inner_border_color;
int accent_border_color;
int deep_border_color;
int video_class;
#endif

#ifndef __clang__
extern void getviewsettings(struct viewport_type far *settings);
#endif
#ifndef __clang__
extern void setcolor(int color);
#endif
#ifndef __clang__
extern void setfillstyle(int pattern, int color);
#endif
#ifndef __clang__
extern void setlinestyle(int style, unsigned pattern, int thickness);
#endif
#ifndef __clang__
extern void rectangle(int left, int top, int right, int bottom);
#endif

/*
 * Frame the current viewport: rectangles in the outer and inner
 * colours on every adapter; on EGA/VGA (video class 1) four more
 * rings in the accent and deep colours.
 */
int draw_layered_viewport_border(void)
{
    struct viewport_type viewport;

    getviewsettings(&viewport);

    setcolor(outer_border_color);
    setfillstyle(1, outer_border_color);
    setlinestyle(0, 0, 1);
    rectangle(0, 0,
              viewport.right - viewport.left,
              viewport.bottom - viewport.top);

    setcolor(inner_border_color);
    setfillstyle(1, inner_border_color);
    rectangle(1, 1,
              viewport.right - viewport.left - 1,
              viewport.bottom - viewport.top - 1);

    if (video_class != 0 && video_class != 2) {
        setcolor(accent_border_color);
        setfillstyle(1, accent_border_color);
        rectangle(2, 2,
                  viewport.right - viewport.left - 2,
                  viewport.bottom - viewport.top - 2);
        rectangle(3, 3,
                  viewport.right - viewport.left - 3,
                  viewport.bottom - viewport.top - 3);

        setcolor(deep_border_color);
        setfillstyle(1, deep_border_color);
        rectangle(4, 4,
                  viewport.right - viewport.left - 4,
                  viewport.bottom - viewport.top - 4);
        rectangle(5, 5,
                  viewport.right - viewport.left - 5,
                  viewport.bottom - viewport.top - 5);
    }
    return 0;
}
