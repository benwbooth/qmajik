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

extern struct object_cell_shared_state object_cell_shared;
extern struct object_cell_record far * far *object_cell_heads;
extern struct object_cell_definition far * far object_cell_definitions[];
extern struct object_cell_definition far excluded_object_cell_1;
extern struct object_cell_definition far excluded_object_cell_2;
extern struct object_cell_definition far excluded_object_cell_3;
extern struct object_cell_definition far excluded_object_cell_4;
extern void far *find_object_cell_record(void far *records, int kind);
extern int object_cell_random(int limit);
extern void process_object_cell_record(struct object_cell_record far *object,
                                       void far *record);
extern int object_cell_is_visible(int row, int column);
extern void update_object_cell_glyph(int glyph, int row, int column);
extern void draw_object_cell(int mode, int x, int y,
                             unsigned char far *glyph);
extern unsigned int object_cell_row_scale;
extern unsigned int object_cell_column_scale;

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
            find_object_cell_record(object->records, 0x56) == 0) {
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

            if ((record = find_object_cell_record(object->records, 0x55)) !=
                0) {
                if (object_cell_random(100) >= actor_level * 5)
                    return 0;
                process_object_cell_record(object, record);
            }

            object_cell_shared.display[row].cells[column].glyph =
                object_cell_definitions[object->group][object->variant].glyph;
            object_cell_shared.display[row].cells[column].flags |= 1;
            if (object_cell_is_visible(row, column) != 0) {
                object_cell_shared.output_glyph.byte =
                    object_cell_shared.display[row].cells[column].glyph;
                update_object_cell_glyph(object_cell_shared.output_glyph.word,
                                         row, column);
                draw_object_cell(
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
