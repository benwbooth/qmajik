#include "gstate.h"
/* General map-cell record amount update recovered from MAJIK.EXE. */

/* Effect-record view (catalog 1); the magnitude word holds the
   accumulated amount. */
struct amount_record {
    struct amount_record far *next;       /* +0x00 chain link */
    struct amount_record far *previous;   /* +0x04 backward link */
    unsigned int kind;                    /* +0x08 record kind */
    unsigned int handler;                 /* +0x0a handler table index */
    unsigned int flags;                   /* +0x0c attach flags */
    unsigned int tag;                     /* +0x0e second identifier */
    unsigned int strength;                /* +0x10 */
    unsigned int amount;                  /* +0x12 magnitude word: the accumulated amount */
};

/* Eight-byte grid entry (catalog 9); only the record-list slot is read. */
struct map_cell {
    unsigned int object_group;            /* +0x00 indexes the floor/owner list table at 0x40ACA */
    unsigned int actor_group;             /* +0x02 indexes the creature list table at 0x40ACE */
    int record_group;                     /* +0x04 indexes the record list table at 0x40AD2 */
    unsigned int terrain;                 /* +0x06 the position's kind word */
};

typedef struct map_cell map_row[50];

/* Screen/terrain grid cell: glyph plus change/seen bits. */
struct display_cell {
    unsigned char glyph;
    unsigned char flags;                  /* bit 1 marks the square changed */
};

typedef struct display_cell display_row[50];

/* Game-state block view (DGROUP, flat 0x40570; catalog 11). */
struct shared_map_state_record {
    char before_map[0x108];               /* leading state words — unread here */
    map_row far *map_cells;               /* +0x108 the grid pointer */
    char before_display[0x2f];            /* images, view corners, clock, queues — unread here */
    display_row far *display_cells;       /* +0x13b screen/terrain grid pointer */
};

extern unsigned char actor_detach_error;
#define shared_map_state \
    (*(struct shared_map_state_record far *)QMAJIK_GAME_DATA_BASE)
#define object_table \
    (*(void far * far * near *)(&actor_detach_error + 8U))
extern int position_in_bounds(int row, int column);
#ifndef QMAJIK_EFFECT_TRANSLATION_UNIT
extern void far *find_record_by_key_8();
#endif
extern void far *create_word_record();
extern void add_node_chain_to_cell(int row, int column,
                                   struct amount_record far *record);
extern void remove_cell_link(int row, int column,
                             struct amount_record far *record);

/* Adjust the kind record hanging on a square's record list: find it
   (creating and attaching a fresh one when missing), add amount times
   polarity (plus or minus one, passed as unsigned) to its magnitude,
   detach it when the total reaches zero, and mark the square changed. */
int update_cell_record_amount(int row, int column, int kind,
                              unsigned int amount, unsigned int polarity)
{
    struct amount_record far *record;

    if (position_in_bounds(row, column) != 0) {
        record = find_record_by_key_8(
            object_table[
                shared_map_state.map_cells[row][column].record_group],
            kind);
        if (record == 0) {
            record = create_word_record(kind, 0, 0, 0, 0);
            add_node_chain_to_cell(row, column, record);
        }
        if (record != 0) {
            record->amount += amount * polarity;
            if (record->amount == 0)
                remove_cell_link(row, column, record);
        }
        shared_map_state.display_cells[row][column].flags |= 1;
    }
    return 0;
}
