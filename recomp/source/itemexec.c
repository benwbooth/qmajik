#include "gstate.h"
/* Item-definition callback execution recovered from MAJIK.EXE. */

struct item_actor {
    char unused_00[0x2b];
    unsigned char row;
    unsigned char column;
    unsigned char flags;
};

struct executable_item {
    char unused_00[8];
    unsigned int definition;
};

struct item_definition {
    char unused_00[4];
    unsigned char glyph;
    char unused_05[10];
    int cell_handler;
    int actor_handler;
    int position_handler;
    char unused_15[12];
};

struct item_map_cell {
    unsigned int record_group;
    char unused_02[6];
};

typedef struct item_map_cell item_map_row[50];

struct item_display_cell {
    unsigned char glyph;
    unsigned char flags;
};

typedef struct item_display_cell item_display_row[50];

struct item_shared_state {
    char unused_0000[0x60];
    unsigned char output_glyph;
    char unused_0061[0xa7];
    item_map_row far *cells;
    char unused_010c[8];
    int view_row;
    int view_column;
    char unused_0118[0x23];
    item_display_row far *display;
    char unused_013f[4];
    struct item_actor far *focus_actor;
};

struct item_screen_state {
    char unused_0000[0x98b];
    unsigned int row_scale;
    char unused_098d[0x0c];
    int draw_context;
    char unused_099b[8];
    unsigned int column_scale;
};

typedef int (far *item_handler)();

#ifdef QMAJIK_TYPEDATA_EXTERNAL
#include "typeview.h"
#define item_definitions ((struct item_definition near *)QMAJIK_TYPE_BYTES)
#define item_handlers ((item_handler near *)(QMAJIK_TYPE_BYTES + 5841))
#else
struct item_definition item_definitions[177];
item_handler item_handlers[1];
#endif

extern unsigned char actor_detach_error;
extern unsigned char display_mode;
#define item_shared \
    (*(struct item_shared_state far *)QMAJIK_GAME_DATA_BASE)
#define item_screen                                                \
    (*(struct item_screen_state far *)                              \
         ((unsigned char far *)&display_mode - 2417U))
#define item_cell_groups \
    (*(void far * far * near *)&actor_detach_error)
extern int position_is_in_view(int row, int column);
extern int path_reaches_coordinate();
extern void moveto(int x, int y);
extern void draw_game_text();

int execute_item_callbacks(struct item_actor far *actor,
                           struct executable_item far *item)
{
    unsigned char glyph;
    void far *cell_record;
    int result;
    unsigned int definition;
    register int row;
    register int column;

    if ((actor->flags & 0x80) != 0)
        return 0;

    row = actor->row;
    column = actor->column;
    glyph = item_definitions[item->definition & 0x7fff].glyph;
    definition = item->definition & 0x7fff;
    result = 0;

    if (glyph != 0 &&
        position_is_in_view(row, column) != 0 &&
        path_reaches_coordinate(item_shared.focus_actor, row, column) != 0) {
        moveto(
            (row - item_shared.view_row + 1) * item_screen.row_scale,
            (column - item_shared.view_column + 1) *
                item_screen.column_scale);
        item_shared.output_glyph = glyph;
        draw_game_text(item_screen.draw_context,
                       &item_shared.output_glyph);
        item_shared.display[row][column].glyph = item_shared.output_glyph;
        item_shared.display[row][column].flags |= 1;
    }

    if (item_definitions[definition].actor_handler != 0)
        result = item_handlers[
            item_definitions[definition].actor_handler](actor, item);

    if (item_definitions[definition].cell_handler != 0) {
        if ((cell_record = item_cell_groups[
                 item_shared.cells[row][column].record_group]) != 0)
            result = item_handlers[
                item_definitions[definition].cell_handler](cell_record,
                                                           item);
    }

    if (item_definitions[definition].position_handler != 0)
        result = item_handlers[
            item_definitions[definition].position_handler](item, row,
                                                           column);
    return result;
}
