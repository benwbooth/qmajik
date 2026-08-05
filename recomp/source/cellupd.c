#include "gstate.h"
/* General map-cell record amount update recovered from MAJIK.EXE. */

/* Unsigned magnitude overlay: the original deliberately performs unsigned
   amount-by-polarity arithmetic, so the canonical signed magnitude field is
   not interchangeable here. */
/* Unsigned magnitude view: arithmetic here deliberately wraps as a word,
   unlike the signed magnitude in the canonical effect record. */
struct unsigned_amount_record {
    struct unsigned_amount_record far *next;       /* +0x00 chain link */
    struct unsigned_amount_record far *previous;   /* +0x04 backward link */
    unsigned int kind;                    /* +0x08 record kind */
    unsigned int handler;                 /* +0x0a handler table index */
    unsigned int flags;                   /* +0x0c attach flags */
    unsigned int tag;                     /* +0x0e second identifier */
    unsigned int strength;                /* +0x10 */
    unsigned int amount;                  /* +0x12 magnitude word: the accumulated amount */
};

extern unsigned char floor_list_table;
#define object_table \
    (*(void far * far * near *)(&floor_list_table + 8U))
extern int position_in_bounds(int row, int column);
#ifndef QMAJIK_EFFECT_TRANSLATION_UNIT
extern void far *find_record_by_kind();
#endif
extern void far *make_record();
extern void add_node_chain_to_cell(int row, int column,
                                   struct unsigned_amount_record far *record);
extern void remove_cell_link(int row, int column,
                             struct unsigned_amount_record far *record);

/* Adjust the kind record hanging on a square's record list: find it
   (creating and attaching a fresh one when missing), add amount times
   polarity (plus or minus one, passed as unsigned) to its magnitude,
   detach it when the total reaches zero, and mark the square changed. */
int update_cell_record_amount(int row, int column, int kind,
                              unsigned int amount, unsigned int polarity)
{
    struct unsigned_amount_record far *record;

    if (position_in_bounds(row, column) != 0) {
        record = find_record_by_kind(
            object_table[
                shared_game_state.grid[row][column].record_list],
            kind);
        if (record == 0) {
            record = make_record(kind, 0, 0, 0, 0);
            add_node_chain_to_cell(row, column, record);
        }
        if (record != 0) {
            record->amount += amount * polarity;
            if (record->amount == 0)
                remove_cell_link(row, column, record);
        }
        shared_game_state.screen_cells[row][column].flags |=
            QMAJIK_TERRAIN_CHANGED;
    }
    return 0;
}
