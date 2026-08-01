/* Hazard-record neutralization and cell redraw recovered from MAJIK.EXE. */

struct hazard_record {
    struct hazard_record far *next;
    char unused_04[0x0e];
    unsigned char subtype;
    unsigned char category;
    void far *records;
};

struct hazard_definition {
    unsigned char glyph;
    char unused_01[10];
};

struct hazard_cell {
    int list_index;
    char unused_02[6];
};

struct hazard_row {
    struct hazard_cell cells[50];
};

struct hazard_display_cell {
    unsigned char glyph;
    unsigned char flags;
};

struct hazard_display_row {
    struct hazard_display_cell cells[50];
};

struct hazard_shared_state {
    char unused_0000[0x60];
    unsigned char output_glyph;
    char unused_0061[0xa7];
    struct hazard_row far *cells;
    char unused_010c[8];
    int view_row;
    int view_column;
    char unused_0118[0x23];
    struct hazard_display_row far *display;
};

struct hazard_kind42 {
    char unused_00[0x0a];
    int value;
};

struct hazard_kind55 {
    char unused_00[8];
    int first_value;
    char unused_0a[4];
    int second_value;
};

extern struct hazard_shared_state shared_hazard_state;
extern struct hazard_record far * far *hazard_cell_heads;
extern struct hazard_definition far * far hazard_definitions[];
extern void far *find_hazard_record(void far *records, int kind);
extern int recalculate_hazard_glyph(int row, int column);
extern int hazard_position_is_visible(int row, int column);
extern void move_hazard_cursor(int x, int y);
extern void draw_hazard_glyph(int mode, unsigned char far *glyph);
extern unsigned int hazard_row_scale;
extern unsigned int hazard_column_scale;

int clear_map_hazard(int unused_first, int unused_second,
                     register int row, register int column)
{
    struct hazard_record far *record;
    void far *found;

    record = hazard_cell_heads[
        shared_hazard_state.cells[row].cells[column].list_index];
    while (record != 0) {
        if (hazard_definitions[record->category][record->subtype].glyph == '^' ||
            find_hazard_record(record->records, 0x56) != 0) {
            if ((found = find_hazard_record(record->records, 0x42)) != 0)
                ((struct hazard_kind42 far *)found)->value = 0x79;

            found = find_hazard_record(record->records, 0x55);
            if (found != 0) {
                ((struct hazard_kind55 far *)found)->first_value = 0;
                ((struct hazard_kind55 far *)found)->second_value = 0;
            }

            shared_hazard_state.display[row].cells[column].glyph =
                recalculate_hazard_glyph(row, column) & 0xff;
            if (hazard_position_is_visible(row, column) != 0) {
                move_hazard_cursor(
                    (row - shared_hazard_state.view_row + 1) *
                        hazard_row_scale,
                    (column - shared_hazard_state.view_column + 1) *
                        hazard_column_scale);
                shared_hazard_state.output_glyph =
                    shared_hazard_state.display[row].cells[column].glyph;
                draw_hazard_glyph(0, &shared_hazard_state.output_glyph);
            }
            shared_hazard_state.display[row].cells[column].flags |= 1;
            return 0;
        }
        record = record->next;
    }
    return 1;
}
