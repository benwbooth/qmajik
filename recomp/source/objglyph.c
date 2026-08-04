#include "gstate.h"
/* Object-driven map glyph refresh recovered from MAJIK.EXE. */

struct glyph_record {
    struct glyph_record far *next;
    char unused_04[4];
    unsigned int kind;
};

struct glyph_object {
    struct glyph_object far *next;
    char unused_04[0x0e];
    unsigned char variant;
    unsigned char group;
    struct glyph_record far *records;
};

struct glyph_variant {
    unsigned char glyph;
    char unused_01[10];
};

struct glyph_cell {
    unsigned int object_group;
    char unused_02[6];
};

typedef struct glyph_cell glyph_row[50];

struct glyph_display_cell {
    unsigned char glyph;
    unsigned char flags;
};

typedef struct glyph_display_cell glyph_display_row[50];

union glyph_output {
    unsigned int word;
    struct {
        unsigned char low;
        unsigned char high;
    } bytes;
};

struct glyph_shared_state {
    char unused_0000[0x60];
    union glyph_output output;
    char unused_0062[0xa6];
    glyph_row far *map;
    char unused_010c[8];
    int view_row;
    int view_column;
    char unused_0118[0x23];
    glyph_display_row far *display;
};

struct glyph_screen_state {
    char unused_0000[0x98b];
    unsigned int row_scale;
    char unused_098d[0x0c];
    int draw_context;
    char unused_099b[8];
    unsigned int column_scale;
};

#define glyph_shared \
    (*(struct glyph_shared_state far *)QMAJIK_GAME_DATA_BASE)
extern unsigned char display_mode;
#define glyph_screen \
    (*(struct glyph_screen_state far *) \
      ((unsigned char far *)&display_mode - 2417U))
extern unsigned char actor_detach_error;
#define glyph_object_groups \
    (*(struct glyph_object far * far * far *)&actor_detach_error)
extern unsigned char nd003a;
#define glyph_variant_groups \
    ((struct glyph_variant far * far *)(&nd003a + 16765U))
#define excluded_glyph_one \
    (*(struct glyph_variant far *)(&nd003a + 16622U))
#define excluded_glyph_two \
    (*(struct glyph_variant far *)(&nd003a + 16633U))
#define excluded_glyph_three \
    (*(struct glyph_variant far *)(&nd003a + 16644U))
#define excluded_glyph_four \
    (*(struct glyph_variant far *)(&nd003a + 16743U))
extern int position_is_in_view();
extern int blink_map_position();
extern int draw_game_text_at();

int refresh_object_glyph(int unused_first, int unused_second,
                         int row_argument, int column_argument)
{
    struct glyph_object far *object;
    struct glyph_record far *record;
    register int row;
    register int column;

    (void)unused_first;
    (void)unused_second;
    column = column_argument;
    row = row_argument;
    object = glyph_object_groups[
        glyph_shared.map[row][column].object_group];
    while (object != 0) {
        if (glyph_variant_groups[object->group] + object->variant !=
                &excluded_glyph_one &&
            glyph_variant_groups[object->group] + object->variant !=
                &excluded_glyph_two &&
            glyph_variant_groups[object->group] + object->variant !=
                &excluded_glyph_three &&
            glyph_variant_groups[object->group] + object->variant !=
                &excluded_glyph_four) {
            record = object->records;
            while (record != 0) {
                if ((record->kind & 0x8000) != 0) {
                    glyph_shared.display[row][column].glyph =
                        glyph_variant_groups[object->group]
                            [object->variant].glyph;
                    glyph_shared.display[row][column].flags |= 1;
                    if (position_is_in_view(row, column) != 0) {
                        glyph_shared.output.bytes.low =
                            glyph_shared.display[row][column].glyph;
                        blink_map_position(glyph_shared.output.word,
                                             row, column);
                        draw_game_text_at(
                            glyph_screen.draw_context,
                            (row - glyph_shared.view_row + 1) *
                                glyph_screen.row_scale,
                            (column - glyph_shared.view_column + 1) *
                                glyph_screen.column_scale,
                            &glyph_shared.output.bytes.low);
                    }
                    else
                        glyph_shared.display[row][column].flags |= 1;
                    return 0;
                }
                record = record->next;
            }
        }
        object = object->next;
    }
    return 0;
}
