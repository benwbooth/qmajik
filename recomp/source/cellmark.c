#include "gstate.h"
/* Wall-cell state update recovered from MAJIK.EXE. */

/* Grid entry (8 bytes per map square); only the terrain word is used. */
struct map_cell {
    int floor_list;                       /* +0x00 floor-list table index */
    int creature;                         /* +0x02 creature-list table index */
    int record_list;                      /* +0x04 record-list table index */
    int terrain;                          /* +0x06 the position's kind word */
};

/* Screen/terrain grid cell: glyph plus change/seen bits. */
struct display_cell {
    unsigned char symbol;
    unsigned char flags;
};

/* Game-state block view (DGROUP, flat 0x40570). */
struct map_state_record {
    char before_cells[0x108];             /* view metrics, tables, pointers — unread here */
    struct map_cell far (*map_cells)[50]; /* +0x108 the grid pointer */
    char before_focus[0x29];              /* images, view corners, clock — unread here */
    void far *focus;                      /* +0x135 the creature currently acting */
    int message_line;                     /* +0x139 which message line is next */
    struct display_cell far (*display_cells)[50]; /* +0x13b screen/terrain grid pointer */
    void far *creatures;                  /* +0x13f head of the creature list */
    void far *hero;                       /* +0x143 the hero pointer */
};

#define map_state \
    (*(struct map_state_record far *)QMAJIK_GAME_DATA_BASE)

static char wall_message[] = "a wall appears!";

/* Turn an open square (terrain 2) into a wall (terrain 3), mark its
   screen cell changed, and announce it when the acting creature is the
   hero and can see the square. */
int mark_wall_cell(void far *record, int row, int column)
{
    if (map_state.map_cells[row][column].terrain == 2) {
        map_state.map_cells[row][column].terrain = 3;
        map_state.display_cells[row][column].flags |= 1;
        if (map_state.focus == map_state.hero &&
            path_reaches_coordinate(map_state.focus, row, column) != 0)
            write_message_line(wall_message);
    }
    return 0;
}


#undef map_state
