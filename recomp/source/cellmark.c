#include "gstate.h"
/* Wall-cell state update recovered from MAJIK.EXE. */

struct map_cell {
    char unused_00[6];
    int state;
};

struct display_cell {
    unsigned char symbol;
    unsigned char flags;
};

struct map_state_record {
    char unused_0000[0x108];
    struct map_cell far (*map_cells)[50];
    char unused_010c[0x29];
    void far *focus;
    char unused_0139[2];
    struct display_cell far (*display_cells)[50];
    char unused_013f[4];
    void far *current_actor;
};

#define map_state \
    (*(struct map_state_record far *)QMAJIK_GAME_DATA_BASE)

static char wall_message[] = "a wall appears!";

int mark_wall_cell(void far *unused, int row, int column)
{
    if (map_state.map_cells[row][column].state == 2) {
        map_state.map_cells[row][column].state = 3;
        map_state.display_cells[row][column].flags |= 1;
        if (map_state.focus == map_state.current_actor &&
            path_reaches_coordinate(map_state.focus, row, column) != 0)
            write_message_line(wall_message);
    }
    return 0;
}


#undef map_state
