#include "gstate.h"
/* Random single-record map spawning recovered from MAJIK.EXE. */

/* Pool record, opaque here. */
struct generated_record {
    char opaque;
};

/* Master variant table entry (33 bytes); only the divisor is read. */
struct effect_variant {
    char before_divisor[3];               /* +0x00 leading bytes, unread here */
    unsigned char divisor;                /* +0x03 spread divisor for the bounded area */
    unsigned char glyph;                  /* +0x04 display glyph */
    char far *name;                       /* +0x05 the definition's name */
    unsigned int flags;                   /* +0x09 behaviour flags */
    unsigned int strength;                /* +0x0b */
    unsigned int handler;                 /* +0x0d handler number */
    unsigned int map_object_handler;      /* +0x0f run while lying on the map */
    unsigned int actor_handler;           /* +0x11 run while on a creature */
    unsigned int direct_handler;          /* +0x13 always run */
    unsigned int record_kind;             /* +0x15 effect kind it creates */
    unsigned int clear_mask;              /* +0x17 state bits its expiry clears */
    unsigned int duration_scale;          /* +0x19 */
    char far *description;                /* +0x1b condition text */
    unsigned int record_handler;          /* +0x1f handler stored into created records */
};

/* Grid entry (8 bytes per map square); only the terrain word is used. */
struct map_cell {
    int floor_list;                       /* +0x00 floor-list table index */
    int creature;                         /* +0x02 creature-list table index */
    int record_list;                      /* +0x04 record-list table index */
    int kind;                             /* +0x06 the position's terrain word; 2 = open floor */
};

typedef struct map_cell map_row[50];

/* Game-state block view (DGROUP, flat 0x40570). */
struct shared_map_state_record {
    char before_cells[0x108];             /* view metrics, tables, pointers — unread here */
    map_row far *map_cells;               /* +0x108 the grid pointer */
    char before_wipe[4];                  /* +0x10c unread here */
    void far *wipe_image;                 /* +0x110 the blank-square image */
    int view_row;                         /* +0x114 top map row the view shows */
    int view_column;                      /* +0x116 left map column the view shows */
    char before_clock[6];                 /* +0x118 unread here */
    int game_clock;                       /* +0x11e the turn counter */
    int room_value;                       /* +0x120 the dungeon level word ("DunLev") */
};

extern unsigned char master_variant_table_end;
#define shared_map_state \
    (*(struct shared_map_state_record far *)QMAJIK_GAME_DATA_BASE)
#define effect_variants ((struct effect_variant far *)(&master_variant_table_end - 4257U))
extern int random_below(int limit);

/* Spawn one area record on a random open square of the visible screen:
   pick kind 0x803e (4 in 10), else 0x803d (6 in 10 of the rest), else
   0x803f, with magnitude level/4+1, spread it over an area scaled down
   by the variant's divisor, then free the template record. */
int spawn_random_single_record(void)
{
    int scaled_value;
    int column;
    struct generated_record far *record;
    register unsigned int kind;
    register int row;

    play_sound_effect(14);
    if (random_below(10) < 4)
        kind = 0x803e;
    else if (random_below(10) < 6)
        kind = 0x803d;
    else
        kind = 0x803f;

    scaled_value = (shared_map_state.room_value / 4 + 1) /
        effect_variants[kind & 0x7fff].divisor;
    record = make_record(kind, 0,
                                shared_map_state.room_value / 4 + 1,
                                0, 0);

    do {
        row = random_below(24) + shared_map_state.view_row - 1;
        column = random_below(16) + shared_map_state.view_column - 1;
    } while (shared_map_state.map_cells[row][column].kind != 2);

    apply_bounded_area(record, scaled_value, row, column);
    free_record_chain(record);
    return 0;
}


#undef effect_variants
#undef shared_map_state
