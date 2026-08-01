/* Definition-driven map-field construction recovered from MAJIK.EXE. */

struct field_source {
    char unused_00[8];
    unsigned int kind;
    char unused_0a[8];
    int amount;
};

struct field_record {
    char unused_00[0x0c];
    unsigned int flags;
};

struct field_definition {
    char unused_00[0x0b];
    int first_value;
    char unused_0d[4];
    int optional_kind;
    char unused_13[2];
    int record_kind;
    char unused_17[10];
};

struct field_cell {
    char unused_00[6];
    int type;
};

struct field_row {
    struct field_cell cells[50];
};

struct field_display_cell {
    unsigned char glyph;
    unsigned char flags;
};

struct field_display_row {
    struct field_display_cell cells[50];
};

struct field_shared_state {
    char unused_0000[0x108];
    struct field_row far *cells;
    char unused_010c[0x2f];
    struct field_display_row far *display;
};

extern struct field_shared_state shared_field_state;
extern struct field_definition far field_definitions[];
extern int field_position_is_valid(int row, int column);
extern struct field_record far *create_field_record(
    int kind, int first, int amount, int optional, int final_value);
extern void link_field_record(struct field_record far *parent,
                              struct field_record far *child);
extern void place_field_record(int row, int column,
                               struct field_record far *field);
extern void schedule_field_event(int delay, int first, int second,
                                 int third, int fourth,
                                 struct field_record far *field,
                                 int event, int priority, int final_value);

int generate_map_field(struct field_source far *source,
                       register int row, int column)
{
    struct field_record far *field;
    struct field_record far *position;
    struct field_record far *event;
    int cell_type;
    register int definition;

    if (field_position_is_valid(row, column) != 0) {
        definition = source->kind & 0x7fff;
        cell_type = shared_field_state.cells[row].cells[column].type;
        if (cell_type != 3 && cell_type != 8) {
            field = create_field_record(
                field_definitions[definition].record_kind,
                field_definitions[definition].first_value,
                source->amount,
                field_definitions[definition].optional_kind == 0
                    ? 0 : 0x3f1,
                field_definitions[definition].optional_kind);
            field->flags |= 1;

            position = create_field_record(0x47, 0,
                                           row << 8 | column, 0, 0);
            link_field_record(field, position);
            position->flags |= 1;

            event = create_field_record(0x46, 0, 0x23, 0x413, 0);
            link_field_record(position, event);
            event->flags |= 1;

            position = create_field_record(0x45c, 0,
                                           source->amount, 0, 0);
            link_field_record(event, position);
            place_field_record(row, column, field);
            shared_field_state.display[row].cells[column].flags |= 1;
            schedule_field_event(0x14, 0, 0, 0, 0, field,
                                 0x14, 0x98, 0);
        }
    }
    return 0;
}
