/* Empty map-cell glyph reconstruction recovered from MAJIK.EXE. */

struct mapchar_cell {
    char unused_00[6];
    int terrain_kind;
};

struct mapchar_row {
    struct mapchar_cell cells[50];
};

struct mapchar_display_cell {
    unsigned char glyph;
    unsigned char flags;
};

struct mapchar_display_row {
    struct mapchar_display_cell cells[50];
};

struct mapchar_shared_state {
    char unused_0000[0x60];
    unsigned char output_glyph;
    char unused_0061[0xa7];
    struct mapchar_row far *cells;
    char unused_010c[8];
    int view_row;
    int view_column;
    char unused_0118[0x23];
    struct mapchar_display_row far *display;
};

struct mapchar_terrain_definition {
    unsigned char glyph;
    char unused_01[10];
};

extern struct mapchar_shared_state shared_mapchar_state;
extern struct mapchar_terrain_definition mapchar_terrain_definitions[];
extern int mapchar_wall_attribute;
extern int mapchar_display_code(int row, int column);
extern int mapchar_special_cell(int row, int column);
extern int mapchar_position_is_visible(int row, int column);
extern void move_mapchar_cursor(int x, int y);
extern void draw_mapchar_glyph(int mode, unsigned char far *glyph);
extern unsigned int mapchar_row_scale;
extern unsigned int mapchar_column_scale;

int refresh_empty_mapchar(int unused_first, int unused_second,
                          register int row, register int column)
{
    int terrain_kind;
    int display_code;

    if (shared_mapchar_state.display[row].cells[column].glyph == ' ') {
        terrain_kind =
            shared_mapchar_state.cells[row].cells[column].terrain_kind;
        display_code = mapchar_display_code(row, column);
        if ((terrain_kind != 3 && display_code != 0xdb) ||
            mapchar_special_cell(row, column) == 0) {
            if ((display_code & 0xff) == 0xdb &&
                (display_code >> 8) == mapchar_wall_attribute) {
                shared_mapchar_state.display[row].cells[column].glyph =
                    display_code & 0xff;
            } else {
                shared_mapchar_state.display[row].cells[column].glyph =
                    mapchar_terrain_definitions[terrain_kind].glyph;
            }
            if (mapchar_position_is_visible(row, column)) {
                move_mapchar_cursor(
                    (row - shared_mapchar_state.view_row + 1) *
                        mapchar_row_scale,
                    (column - shared_mapchar_state.view_column + 1) *
                        mapchar_column_scale);
                shared_mapchar_state.output_glyph =
                    shared_mapchar_state.display[row].cells[column].glyph;
                draw_mapchar_glyph(0, &shared_mapchar_state.output_glyph);
            } else {
                shared_mapchar_state.display[row].cells[column].flags |= 1;
            }
        }
    }
    return 0;
}
