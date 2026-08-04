#include "gstate.h"
/* Hidden-hazard glyph reveal recovered from MAJIK.EXE. */

/* Item record on the square's floor list. */
struct reveal_record {
    struct reveal_record far *next;       /* +0x00 chain link */
    void far *previous;                   /* +0x04 backward link */
    int level;                            /* +0x08 clamped item level */
    unsigned char quality;                /* +0x0a */
    unsigned char appearance;             /* +0x0b */
    unsigned char grade;                  /* +0x0c */
    unsigned char row;                    /* +0x0d */
    unsigned char column;                 /* +0x0e */
    unsigned char variant;                /* +0x0f */
    unsigned int flags;                   /* +0x10 item flags */
    unsigned char subtype;                /* +0x12 kind within the class table */
    unsigned char category;               /* +0x13 which class table */
    void far *records;                    /* +0x14 the item's effect chain */
};

/* Kind entry (11 bytes) inside a class table; only the glyph is read. */
struct reveal_definition {
    unsigned char glyph;                  /* +0x00 the kind's ground glyph */
    char far *name;                       /* +0x01 the kind's name */
    void far *variants;                   /* +0x05 the kind's variant table */
    unsigned int rank_flags;              /* +0x09 */
};

/* Grid entry (8 bytes per map square); only the floor list is used. */
struct reveal_cell {
    int list_index;                       /* +0x00 floor-list table index */
    int creature;                         /* +0x02 creature-list table index */
    int record_list;                      /* +0x04 record-list table index */
    int terrain;                          /* +0x06 the position's kind word */
};

struct reveal_row {
    struct reveal_cell cells[50];
};

/* Screen/terrain grid cell: glyph plus change/seen bits. */
struct reveal_display_cell {
    unsigned char glyph;
    unsigned char flags;
};

struct reveal_display_row {
    struct reveal_display_cell cells[50];
};

/* Game-state block view (DGROUP, flat 0x40570). */
struct reveal_shared_state {
    char before_output_glyph[0x60];       /* leading state words — unread here */
    unsigned char output_glyph;           /* +0x60 the one-character string glyphs are drawn through */
    char before_cells[0xa7];              /* messages, view metrics, tables — unread here */
    struct reveal_row far *cells;         /* +0x108 the grid pointer */
    char before_wipe[4];                  /* +0x10c unread here */
    void far *wipe_image;                 /* +0x110 the blank-square image */
    int view_row;                         /* +0x114 top map row the view shows */
    int view_column;                      /* +0x116 left map column the view shows */
    char before_display[0x23];            /* clock, level, view corners, queues — unread here */
    struct reveal_display_row far *display; /* +0x13b screen/terrain grid pointer */
};

extern unsigned char actor_detach_error;
extern unsigned char nd003a;
extern unsigned char display_mode;
#define shared_reveal_state \
    (*(struct reveal_shared_state far *)QMAJIK_GAME_DATA_BASE)
#define reveal_cell_heads \
    (*(struct reveal_record far * far * far *)&actor_detach_error)
#define reveal_definitions \
    ((struct reveal_definition far * far * far)(&nd003a + 16765U))
#define reveal_row_scale \
    (*(unsigned int far *)(&display_mode + 26U))
#define reveal_column_scale \
    (*(unsigned int far *)(&display_mode + 50U))

/* Reveal a hidden hazard on the square: find the floor record with a
   kind-0x8085 effect but no kind-0x55 concealment, put its kind's
   ground glyph on the screen grid, and draw it when the square is in
   view (otherwise mark the cell changed).  The record far pointer in
   the first two words is unused. */
int reveal_hidden_hazard(int record_offset, int record_segment,
                         register int row, register int column)
{
    struct reveal_record far *record;

    record = reveal_cell_heads[
        shared_reveal_state.cells[row].cells[column].list_index];
    while (record != 0) {
        if (find_record_by_key_8(record->records, 0x55) == 0 &&
            find_record_by_key_8(record->records, 0x8085) != 0) {
            shared_reveal_state.display[row].cells[column].glyph =
                reveal_definitions[record->category][record->subtype].glyph;
            if (position_is_in_view(row, column) != 0) {
                moveto(
                    (row - shared_reveal_state.view_row + 1) *
                        reveal_row_scale,
                    (column - shared_reveal_state.view_column + 1) *
                        reveal_column_scale);
                shared_reveal_state.output_glyph =
                    shared_reveal_state.display[row].cells[column].glyph;
                draw_game_text(0, &shared_reveal_state.output_glyph);
            } else {
                shared_reveal_state.display[row].cells[column].flags |= 1;
            }
            return 0;
        }
        record = record->next;
    }
    return 1;
}


#undef reveal_column_scale
#undef reveal_row_scale
#undef reveal_definitions
#undef reveal_cell_heads
#undef shared_reveal_state
