#include "gstate.h"
/* Floor-scatter record chains laid on open squares, recovered from MAJIK.EXE. */

/* One 8-byte grid square (see recomp/NAMING.md); only the terrain word
   is read here. The map_cell/map_row/shared_map_state_record tags are
   renamed per-fragment by mapall.c's population_* defines. */
struct map_cell {
    int floor_slot;    /* +0x00: indexes the floor list table at 0x40ACA */
    int creature_slot; /* +0x02: indexes the creature list table at 0x40ACE */
    int room_slot;     /* +0x04: indexes the record list table at 0x40AD2 */
    int terrain;       /* +0x06: square kind (2 marked, 3 walled, 6 plain, 8 carved) */
};

/* Partial view of a pool record (see recomp/NAMING.md): the shared
   header down to the flags word the event pump dispatches on. */
struct generated_record {
    struct generated_record far *next;     /* +0x00 */
    struct generated_record far *previous; /* +0x04 */
    unsigned int kind;                     /* +0x08: the record's kind word */
    unsigned int handler;                  /* +0x0a: index into the handler table at 0x4E121 */
    unsigned int flags;                    /* +0x0c: flags callers set as they attach */
};

typedef struct map_cell map_row[50];

/* Partial view of the game-state block at DGROUP 0x40570 (see
   recomp/NAMING.md): only the grid pointer and the dungeon level are
   read here. */
struct shared_map_state_record {
    char dgroup_prefix[10];    /* the ten runtime bytes before the first C data object (gstate.h) */
    int chosen_rubble_glyph;   /* +0x0a: the level's rubble glyph word (0x4057A) */
    int view_width;            /* +0x0c: (0x4057C) */
    int view_height;           /* +0x0e: (0x4057E) */
    int column_steps[10];      /* +0x10: per-direction column deltas (0x40580) */
    int row_steps[10];         /* +0x24: per-direction row deltas (0x40594) */
    char direction_ring[40];   /* +0x38: the direction ring pairs mapfeat walks (0x405A8) */
    char glyph_echo[12];       /* +0x60: one-character glyph/echo string; extent undetermined */
    int map_showing;           /* +0x6c: zero until the dungeon view is on screen (0x405DC) */
    char spare_state[0x92];    /* +0x6e: undetermined game-state bytes */
    void far *wipe_tile;       /* +0x100: (0x40670) */
    void far *region_buffer;   /* +0x104: (0x40674) */
    map_row far *grid;         /* +0x108: the 100x50 map grid (0x40678) */
    char spare_pointer[4];     /* +0x10c: undetermined (0x4067C) */
    void far *wipe_image;      /* +0x110: (0x40680) */
    int view_top;              /* +0x114: (0x40684) */
    int view_left;             /* +0x116: (0x40686) */
    char spare_words[6];       /* +0x118: undetermined */
    int game_clock;            /* +0x11e: the turn counter (0x4068E) */
    int dungeon_level;         /* +0x120: "DunLev" (0x40690) */
};

#define shared_map_state \
    (*(struct shared_map_state_record far *)QMAJIK_GAME_DATA_BASE)
extern int random_below(int limit);
extern void far *create_word_record();
extern void insert_node_after(struct generated_record far *first,
                                   struct generated_record far *second);
extern int add_node_chain_to_cell();
extern void create_chained_cell_entity(int row, int column);

/* Scatter three-record chains over twenty-five open-floor squares (the
   mapall TU's scatter_random_object_groups; run for the rare
   floor-scatter maps only). Each chain - built by create_word_record
   with (kind, strength, magnitude, tag, handler) - is a kind-0x429
   record (tag 0x45E, handler 0x11, magnitude d10), a kind-0x47 record
   whose magnitude packs the square as (row << 8) | column, and a
   kind-0x48 record with magnitude 0xA7 and the guard tag 0x413; the
   first two get their low flag bit set as they attach. Past dungeon
   level twenty, half the squares also get a chained cell entity. */
int populate_random_linked_records()
{
    struct generated_record far *first;
    struct generated_record far *second;
    struct generated_record far *third;
    int index;
    register int row;
    register int column;

    for (index = 0; index < 25; ++index) {
        do {
            row = random_below(98) + 1;
            column = random_below(48) + 1;
        } while (shared_map_state.grid[row][column].terrain != 2);

        first = create_word_record(0x429, 0, random_below(10),
                                        0x45e, 0x11);
        first->flags |= 1;
        second = create_word_record(0x47, 0,
                                         (row << 8) | column, 0, 0);
        insert_node_after(first, second);
        second->flags |= 1;
        third = create_word_record(0x48, 0, 0xa7, 0x413, 0);
        insert_node_after(second, third);
        add_node_chain_to_cell(row, column, first);

        if (shared_map_state.dungeon_level > 20 && random_below(20) < 10)
            create_chained_cell_entity(row, column);
    }
    return 0;
}
