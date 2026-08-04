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
extern int near display_value_09a1;
extern int near display_value_09ad;
extern int near display_value_099b;
extern int near display_mode;
#define outer_border_color text_colour
#define inner_border_color display_value_09a1
#define accent_border_color display_value_09ad
#define deep_border_color display_value_099b
#else
int outer_border_color;
int inner_border_color;
int accent_border_color;
int deep_border_color;
int display_mode;
#endif

extern void getviewsettings(struct viewport_type far *settings);
extern void setcolor(int color);
extern void setfillstyle(int pattern, int color);
extern void setlinestyle(int style, unsigned pattern, int thickness);
extern void rectangle(int left, int top, int right, int bottom);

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

    if (display_mode != 0 && display_mode != 2) {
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
