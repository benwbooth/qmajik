#include "gstate.h"
/* Object-cell glyph selection and redraw recovered from MAJIK.EXE. */

struct object_cell_record {
    struct object_cell_record far *next;
    char unused_04[0x0c];
    unsigned int flags;
    unsigned char variant;
    unsigned char group;
    void far *records;
};

struct object_cell_definition {
    unsigned char glyph;
    char unused_01[10];
};

struct object_map_cell {
    int list_index;
    char unused_02[6];
};

struct object_map_row {
    struct object_map_cell cells[50];
};

struct object_display_cell {
    unsigned char glyph;
    unsigned char flags;
};

struct object_display_row {
    struct object_display_cell cells[50];
};

struct object_cell_shared_state {
    char unused_0000[0x60];
    union {
        unsigned int word;
        unsigned char byte;
    } output_glyph;
    char unused_0062[0xa6];
    struct object_map_row far *cells;
    char unused_010c[8];
    int view_row;
    int view_column;
    char unused_0118[0x23];
    struct object_display_row far *display;
};

struct object_cell_actor {
    char unused_00[0x12];
    int level;
};

#define object_cell_shared \
    (*(struct object_cell_shared_state far *)QMAJIK_GAME_DATA_BASE)
extern unsigned char actor_detach_error;
#define object_cell_heads \
    (*(struct object_cell_record far * far * far *)&actor_detach_error)
extern unsigned char nd003a;
#define object_cell_definitions \
    ((struct object_cell_definition far * far *)(&nd003a + 16765U))
#define excluded_object_cell_1 \
    (*(struct object_cell_definition far *)(&nd003a + 16622U))
#define excluded_object_cell_2 \
    (*(struct object_cell_definition far *)(&nd003a + 16633U))
#define excluded_object_cell_3 \
    (*(struct object_cell_definition far *)(&nd003a + 16677U))
#define excluded_object_cell_4 \
    (*(struct object_cell_definition far *)(&nd003a + 16644U))
extern void far * find_record_by_key_8();
extern int random_below();
extern int detach_and_free_object_run();
extern int position_is_in_view();
extern int blink_map_position();
extern int draw_game_text_at();
extern unsigned char display_mode;
#define object_cell_row_scale \
    (*(unsigned int far *)(&display_mode + 26U))
#define object_cell_column_scale \
    (*(unsigned int far *)(&display_mode + 50U))

int refresh_object_cell(struct object_cell_actor far *actor,
                        register int row, register int column)
{
    struct object_cell_record far *object;
    void far *record;
    int actor_level;

    actor_level = actor->level;
    object = object_cell_heads[
        object_cell_shared.cells[row].cells[column].list_index];
    while (object != 0) {
        if ((object->flags & 0x10) == 0 &&
            find_record_by_key_8(object->records, 0x56) == 0) {
            if (&object_cell_definitions[object->group][object->variant] ==
                &excluded_object_cell_1)
                return 0;
            if (&object_cell_definitions[object->group][object->variant] ==
                &excluded_object_cell_2)
                return 0;
            if (&object_cell_definitions[object->group][object->variant] ==
                &excluded_object_cell_3)
                return 0;
            if (&object_cell_definitions[object->group][object->variant] ==
                &excluded_object_cell_4)
                return 0;

            if ((record = find_record_by_key_8(object->records, 0x55)) !=
                0) {
                if (random_below(100) >= actor_level * 5)
                    return 0;
                detach_and_free_object_run(object, record);
            }

            object_cell_shared.display[row].cells[column].glyph =
                object_cell_definitions[object->group][object->variant].glyph;
            object_cell_shared.display[row].cells[column].flags |= 1;
            if (position_is_in_view(row, column) != 0) {
                object_cell_shared.output_glyph.byte =
                    object_cell_shared.display[row].cells[column].glyph;
                blink_map_position(object_cell_shared.output_glyph.word,
                                         row, column);
                draw_game_text_at(
                    0,
                    (row - object_cell_shared.view_row + 1) *
                        object_cell_row_scale,
                    (column - object_cell_shared.view_column + 1) *
                        object_cell_column_scale,
                    &object_cell_shared.output_glyph.byte);
            } else {
                object_cell_shared.display[row].cells[column].flags |= 1;
            }
            return 0;
        }

        while ((object->flags & 1) != 0) {
            object = object->next;
        }
        if (object != 0)
            object = object->next;
    }
    return 0;
}
