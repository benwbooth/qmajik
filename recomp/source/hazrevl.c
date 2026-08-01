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

extern struct reveal_shared_state shared_reveal_state;
extern struct reveal_record far * far *reveal_cell_heads;
extern struct reveal_definition far * far reveal_definitions[];
extern void far *find_reveal_record(void far *records, int kind);
extern int reveal_position_is_visible(int row, int column);
extern void move_reveal_cursor(int x, int y);
extern void draw_reveal_glyph(int mode, unsigned char far *glyph);
extern unsigned int reveal_row_scale;
extern unsigned int reveal_column_scale;

int reveal_hidden_hazard(int unused_first, int unused_second,
                         register int row, register int column)
{
    struct reveal_record far *record;

    record = reveal_cell_heads[
        shared_reveal_state.cells[row].cells[column].list_index];
    while (record != 0) {
        if (find_reveal_record(record->records, 0x55) == 0 &&
            find_reveal_record(record->records, 0x8085) != 0) {
            shared_reveal_state.display[row].cells[column].glyph =
                reveal_definitions[record->category][record->subtype].glyph;
            if (reveal_position_is_visible(row, column) != 0) {
                move_reveal_cursor(
                    (row - shared_reveal_state.view_row + 1) *
                        reveal_row_scale,
                    (column - shared_reveal_state.view_column + 1) *
                        reveal_column_scale);
                shared_reveal_state.output_glyph =
                    shared_reveal_state.display[row].cells[column].glyph;
                draw_reveal_glyph(0, &shared_reveal_state.output_glyph);
            } else {
                shared_reveal_state.display[row].cells[column].flags |= 1;
            }
            return 0;
        }
        record = record->next;
    }
    return 1;
}
