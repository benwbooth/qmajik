#include "gstate.h"
/* Definition-linked 0x429 map field recovered from MAJIK.EXE. */

struct field429_source {
    char unused_00[8];
    unsigned int kind;
    char unused_0a[8];
    int amount;
};

struct field429_record {
    char unused_00[0x0c];
    unsigned int flags;
};

struct field429_definition {
    char unused_00[0x0b];
    int first_value;
    char unused_0d[4];
    int optional_kind;
    char unused_13[2];
    int record_kind;
    char unused_17[10];
};

struct field429_cell {
    char unused_00[6];
    int type;
};

struct field429_row {
    struct field429_cell cells[50];
};

struct field429_display_cell {
    unsigned char glyph;
    unsigned char flags;
};

struct field429_display_row {
    struct field429_display_cell cells[50];
};

struct field429_shared_state {
    char unused_0000[0x108];
    struct field429_row far *cells;
    char unused_010c[0x2f];
    struct field429_display_row far *display;
};

#define shared_field429_state \
    (*(struct field429_shared_state far *)QMAJIK_GAME_DATA_BASE)
extern unsigned char type_data_tail;
#define field429_definitions \
    ((struct field429_definition far *)(&type_data_tail - 4257U))
#define field429_initial_value \
    (*(int far *)(&type_data_tail + 30899U))
extern int position_in_bounds();
extern void far * create_word_record();
extern int insert_node_after();
extern int add_node_chain_to_cell();
extern int create_event_record();

int generate_field429(struct field429_source far *source,
                      register int row, int column)
{
    struct field429_record far *field;
    struct field429_record far *position;
    struct field429_record far *event;
    int cell_type;
    register int definition;

    if (position_in_bounds(row, column) != 0) {
        definition = source->kind & 0x7fff;
        cell_type = shared_field429_state.cells[row].cells[column].type;
        if (cell_type != 3 && cell_type != 8) {
            field = create_word_record(0x429, field429_initial_value,
                                           source->amount, 0x45e, 0x11);
            field->flags |= 1;

            position = create_word_record(0x47, 0,
                                              row << 8 | column, 0, 0);
            insert_node_after(field, position);
            position->flags |= 1;

            event = create_word_record(0x48, 0, 0xa7, 0x413, 0);
            insert_node_after(position, event);

            if (field429_definitions[definition].record_kind != 0) {
                event = create_word_record(
                    field429_definitions[definition].record_kind,
                    field429_definitions[definition].first_value,
                    source->amount, 0x3f1,
                    field429_definitions[definition].optional_kind);
                event->flags |= 1;
                insert_node_after(field, event);
                field->flags |= 2;
            }

            add_node_chain_to_cell(row, column, field);
            shared_field429_state.display[row].cells[column].flags |= 1;
            create_event_record(100, 0, 0, 0, 0, field,
                                    500, 0x97, 0);
        }
    }
    return 0;
}
