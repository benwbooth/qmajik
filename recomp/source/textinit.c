#include "gstate.h"
/* Graphics text-layout initialization recovered from MAJIK.EXE. */

#ifndef QMAJIK_TEXTINIT_COMMON
#define QMAJIK_TEXTINIT_COMMON

struct shared_display_state_record {
    char unused_0000[0x100];
    void far *first_pointer;
    void far *second_pointer;
    char unused_0108[8];
    void far *third_pointer;
};

#define shared_display_state \
    (*(struct shared_display_state_record far *)QMAJIK_GAME_DATA_BASE)
extern void setgraphmode(int mode);
extern void settextjustify(int horizontal, int vertical);
extern void settextstyle(int font, int direction, int size);
extern void setusercharsize(int first_numerator, int first_denominator,
                            int second_numerator, int second_denominator);
extern int textheight(char far *text);
extern int textwidth(char far *text);
#ifdef QMAJIK_TEXT_TRANSLATION_UNIT
#define finish_graphics_text_layout draw_layered_viewport_border
#else
extern void finish_graphics_text_layout(void);
#endif

#ifdef QMAJIK_TEXT_TRANSLATION_UNIT
extern int near display_mode;
extern int near text_layout_marker;
extern void far * near first_local_pointer;
extern void far * near second_local_pointer;
extern int near viewport_left;
extern int near viewport_top;
extern int near viewport_right;
extern int near viewport_bottom;
extern void far * near third_local_pointer;
extern int near panel_rows;
extern int near resource_stride;
extern int near cell_height;
extern int near cell_width;
extern int near map_rows;
extern int near text_row_height;
extern char near first_driver_name[];
#define graphics_mode display_mode
#define first_numerator viewport_left
#define second_numerator viewport_top
#define first_denominator viewport_right
#define second_denominator viewport_bottom
#define text_metric_one panel_rows
#define text_metric_two resource_stride
#define text_marker_one cell_height
#define text_marker_two cell_width
#define text_marker_three map_rows
#define text_marker_four text_row_height
#define text_height_sample (continue_line + 22)
#define text_width_sample (first_driver_name + 2)
#else
int graphics_mode;
int text_layout_marker;
void far *first_local_pointer;
void far *second_local_pointer;
int first_numerator;
int second_numerator;
int first_denominator;
int second_denominator;
void far *third_local_pointer;
int text_metric_one;
int text_metric_two;
int text_marker_one;
int text_marker_two;
int text_marker_three;
int text_marker_four;
char text_height_sample[] = "E";
char text_width_sample[] = "A";
#endif

#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == 1
int initialize_graphics_text_layout(void)
{
    void far *temporary;

    if (graphics_mode == 2) {
        setgraphmode(0);
        text_layout_marker = 0x23;
        first_numerator = 0x11;
        first_denominator = 0x72;
        settextjustify(0, 2);
        setusercharsize(1, 1, 1, 1);
        settextstyle(0, 0, 0);
        setusercharsize(first_numerator, first_denominator,
                        second_numerator, second_denominator);
        text_marker_one = 9;
        text_marker_two = 9;
        text_metric_one = textheight(text_height_sample) + 1;
        text_metric_two = textwidth(text_width_sample) + 1;

        temporary = shared_display_state.third_pointer;
        shared_display_state.third_pointer = third_local_pointer;
        third_local_pointer = temporary;

        temporary = shared_display_state.first_pointer;
        shared_display_state.first_pointer = first_local_pointer;
        first_local_pointer = temporary;

        temporary = shared_display_state.second_pointer;
        shared_display_state.second_pointer = second_local_pointer;
        second_local_pointer = temporary;

        text_marker_three = 0x23;
        text_marker_four = 0x4e;
    }
    return 0;
}
#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == 2
int initialize_alternate_text_layout(void)
{
    void far *temporary;

    if (graphics_mode == 2) {
        setgraphmode(4);
        text_layout_marker = 0x3c;
        first_numerator = 0x12;
        first_denominator = 0x30;
        settextjustify(0, 2);
        setusercharsize(1, 1, 1, 1);
        settextstyle(0, 0, 0);
        setusercharsize(first_numerator, first_denominator,
                        second_numerator, second_denominator);
        text_marker_one = textheight(text_height_sample) + 1;
        text_marker_two = textwidth(text_width_sample) + 1;
        text_metric_one = text_marker_one;
        text_metric_two = text_marker_two;

        temporary = shared_display_state.third_pointer;
        shared_display_state.third_pointer = third_local_pointer;
        third_local_pointer = temporary;

        temporary = shared_display_state.first_pointer;
        shared_display_state.first_pointer = first_local_pointer;
        first_local_pointer = temporary;

        temporary = shared_display_state.second_pointer;
        shared_display_state.second_pointer = second_local_pointer;
        second_local_pointer = temporary;

        text_marker_three = 0x1e;
        text_marker_four = 0x35;
        finish_graphics_text_layout();
    }
    return 0;
}
#endif
