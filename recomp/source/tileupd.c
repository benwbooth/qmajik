#include "gstate.h"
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

#define shared_map_state \
    (*(struct shared_map_state_record far *)QMAJIK_GAME_DATA_BASE)
extern unsigned char actor_detach_error;
#define terrain_records \
    (*(struct terrain_record far * far * far *) \
      (&actor_detach_error + 4U))
extern int position_is_in_view();
extern int moveto();
extern int draw_game_text();
extern unsigned char display_mode;
#define display_row_scale \
    (*(int far *)(&display_mode + 26U))
#define display_column_scale \
    (*(int far *)(&display_mode + 50U))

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
            if (position_is_in_view(display_row, display_column)) {
                moveto(
                    (display_row - shared_map_state.view_row + 1) *
                        display_row_scale,
                    (display_column - shared_map_state.view_column + 1) *
                        display_column_scale);
                shared_map_state.output_glyph =
                    shared_map_state.display_cells[display_row][display_column].glyph;
                draw_game_text(0, &shared_map_state.output_glyph);
            } else {
                shared_map_state.display_cells[display_row][display_column].flags |= 1;
            }
        }
    }
    return 0;
}
