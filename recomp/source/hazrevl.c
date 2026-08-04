#include "gstate.h"
/* Hidden-hazard glyph reveal recovered from MAJIK.EXE. */

struct reveal_record {
    struct reveal_record far *next;
    char unused_04[0x0e];
    unsigned char subtype;
    unsigned char category;
    void far *records;
};

struct reveal_definition {
    unsigned char glyph;
    char unused_01[10];
};

struct reveal_cell {
    int list_index;
    char unused_02[6];
};

struct reveal_row {
    struct reveal_cell cells[50];
};

struct reveal_display_cell {
    unsigned char glyph;
    unsigned char flags;
};

struct reveal_display_row {
    struct reveal_display_cell cells[50];
};

struct reveal_shared_state {
    char unused_0000[0x60];
    unsigned char output_glyph;
    char unused_0061[0xa7];
    struct reveal_row far *cells;
    char unused_010c[8];
    int view_row;
    int view_column;
    char unused_0118[0x23];
    struct reveal_display_row far *display;
};

extern unsigned char actor_detach_error;
extern unsigned char nd003a;
extern unsigned char display_mode;
#define shared_reveal_state \
    (*(struct reveal_shared_state far *)QMAJIK_GAME_DATA_BASE)
#define reveal_cell_heads \
    (*(struct reveal_record far * far * far *)&actor_detach_error)
#define reveal_definitions \
    ((struct reveal_definition far * far * far)(&nd003a + 16765U))
#define reveal_row_scale \
    (*(unsigned int far *)(&display_mode + 26U))
#define reveal_column_scale \
    (*(unsigned int far *)(&display_mode + 50U))

int reveal_hidden_hazard(int unused_first, int unused_second,
                         register int row, register int column)
{
    struct reveal_record far *record;

    record = reveal_cell_heads[
        shared_reveal_state.cells[row].cells[column].list_index];
    while (record != 0) {
        if (find_record_by_key_8(record->records, 0x55) == 0 &&
            find_record_by_key_8(record->records, 0x8085) != 0) {
            shared_reveal_state.display[row].cells[column].glyph =
                reveal_definitions[record->category][record->subtype].glyph;
            if (position_is_in_view(row, column) != 0) {
                moveto(
                    (row - shared_reveal_state.view_row + 1) *
                        reveal_row_scale,
                    (column - shared_reveal_state.view_column + 1) *
                        reveal_column_scale);
                shared_reveal_state.output_glyph =
                    shared_reveal_state.display[row].cells[column].glyph;
                draw_game_text(0, &shared_reveal_state.output_glyph);
            } else {
                shared_reveal_state.display[row].cells[column].flags |= 1;
            }
            return 0;
        }
        record = record->next;
    }
    return 1;
}


#undef reveal_column_scale
#undef reveal_row_scale
#undef reveal_definitions
#undef reveal_cell_heads
#undef shared_reveal_state
