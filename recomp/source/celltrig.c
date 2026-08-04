#include "gstate.h"
/* Triggered map-cell transition recovered from MAJIK.EXE. */

/* Creature record, only compared by address here. */
struct actor_record {
    char opaque;
};

/* Grid entry (8 bytes per map square); only the terrain word is used. */
struct map_cell {
    int floor_list;                       /* +0x00 floor-list table index */
    int creature;                         /* +0x02 creature-list table index */
    int record_list;                      /* +0x04 record-list table index */
    int terrain;                          /* +0x06 the position's kind word */
};

typedef struct map_cell map_row[50];

/* Screen/terrain grid cell: glyph plus change/seen bits. */
struct display_cell {
    unsigned char symbol;
    unsigned char flags;
};

typedef struct display_cell display_row[50];

/* Game-state block view (DGROUP, flat 0x40570). */
struct shared_map_state_record {
    char before_cells[0x108];             /* view metrics, tables, pointers — unread here */
    map_row far *map_cells;               /* +0x108 the grid pointer */
    char before_focus[0x29];              /* images, view corners, clock — unread here */
    struct actor_record far *focus;       /* +0x135 the creature currently acting */
    int message_line;                     /* +0x139 which message line is next */
    display_row far *display_cells;       /* +0x13b screen/terrain grid pointer */
    void far *creatures;                  /* +0x13f head of the creature list */
    struct actor_record far *hero;        /* +0x143 the hero pointer */
};

#define shared_map_state \
    (*(struct shared_map_state_record far *)QMAJIK_GAME_DATA_BASE)
extern int random_below(int limit);

char cell_transition_message[] = "the wall collapses!";

/* Collapse a wall square (terrain 3 becomes 2), with a four-in-ten
   chance of dropping a freshly made class-9 variant-9 object on it,
   mark the screen cell changed, and announce it when the acting
   creature is the hero and can see the square.  The first two words
   are the triggering record's far pointer, unused. */
int trigger_cell_transition(int record_offset, int record_segment,
                            int row, int column)
{
    void far *record;

    (void)record_offset;
    (void)record_segment;
    if (shared_map_state.map_cells[row][column].terrain == 3) {
        shared_map_state.map_cells[row][column].terrain = 2;
        if (random_below(10) < 4) {
            record = create_generated_actor(9, 9, -1, 1, -1, -1);
            place_map_object(row, column, record);
        }
        shared_map_state.display_cells[row][column].flags |= 1;
        if (shared_map_state.focus == shared_map_state.hero &&
            path_reaches_coordinate(shared_map_state.focus, row, column) != 0)
            write_message_line(cell_transition_message);
    }
    return 0;
}


#undef shared_map_state
