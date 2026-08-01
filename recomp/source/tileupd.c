/* Map display-cell synchronization recovered from MAJIK.EXE. */

struct map_cell {
    int unused_00;
    int terrain_index;
    char unused_04[4];
};

struct display_cell {
    unsigned char glyph;
    unsigned char flags;
};

struct terrain_record {
    char unused_00[0x2e];
    unsigned char glyph;
};

typedef struct map_cell map_row[50];
typedef struct display_cell display_row[50];

struct shared_map_state_record {
    char unused_0000[0x60];
    unsigned char output_glyph;
    char unused_0061[0xa7];
    map_row far *map_cells;
    char unused_010c[8];
    int view_row;
    int view_column;
    char unused_0118[0x23];
    display_row far *display_cells;
};

extern struct shared_map_state_record shared_map_state;
extern struct terrain_record far * far *terrain_records;
extern int position_needs_immediate_draw(int row, int column);
extern void position_graphics_cursor(int row_pixels, int column_pixels);
extern void draw_display_glyph(int mode, unsigned char far *glyph);
extern int display_row_scale;
extern int display_column_scale;

int update_map_display_cell(int unused_1, int unused_2, int row, int column)
{
    struct terrain_record far *terrain;
    register int display_row;
    register int display_column;

    display_column = column;
    display_row = row;
    terrain = terrain_records[
        shared_map_state.map_cells[display_row][display_column].terrain_index];
    if (terrain != 0) {
        if (shared_map_state.display_cells[display_row][display_column].glyph !=
            terrain->glyph) {
            shared_map_state.display_cells[display_row][display_column].glyph =
                terrain->glyph;
            if (position_needs_immediate_draw(display_row, display_column)) {
                position_graphics_cursor(
                    (display_row - shared_map_state.view_row + 1) *
                        display_row_scale,
                    (display_column - shared_map_state.view_column + 1) *
                        display_column_scale);
                shared_map_state.output_glyph =
                    shared_map_state.display_cells[display_row][display_column].glyph;
                draw_display_glyph(0, &shared_map_state.output_glyph);
            } else {
                shared_map_state.display_cells[display_row][display_column].flags |= 1;
            }
        }
    }
    return 0;
}
