#include "gstate.h"
/* Hazard-record neutralization and cell redraw recovered from MAJIK.EXE. */

/* Item record on the square's floor list. */
struct hazard_record {
    struct hazard_record far *next;       /* +0x00 chain link */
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
struct hazard_definition {
    unsigned char glyph;                  /* +0x00 the kind's ground glyph */
    char far *name;                       /* +0x01 the kind's name */
    void far *variants;                   /* +0x05 the kind's variant table */
    unsigned int rank_flags;              /* +0x09 */
};

/* Grid entry (8 bytes per map square); only the floor list is used. */
struct hazard_cell {
    int list_index;                       /* +0x00 floor-list table index */
    int creature;                         /* +0x02 creature-list table index */
    int record_list;                      /* +0x04 record-list table index */
    int terrain;                          /* +0x06 the position's kind word */
};

struct hazard_row {
    struct hazard_cell cells[50];
};

/* Screen/terrain grid cell: glyph plus change/seen bits. */
struct hazard_display_cell {
    unsigned char glyph;
    unsigned char flags;
};

struct hazard_display_row {
    struct hazard_display_cell cells[50];
};

/* Game-state block view (DGROUP, flat 0x40570). */
struct hazard_shared_state {
    char before_output_glyph[0x60];       /* leading state words — unread here */
    unsigned char output_glyph;           /* +0x60 the one-character string glyphs are drawn through */
    char before_cells[0xa7];              /* messages, view metrics, tables — unread here */
    struct hazard_row far *cells;         /* +0x108 the grid pointer */
    char before_wipe[4];                  /* +0x10c unread here */
    void far *wipe_image;                 /* +0x110 the blank-square image */
    int view_row;                         /* +0x114 top map row the view shows */
    int view_column;                      /* +0x116 left map column the view shows */
    char before_display[0x23];            /* clock, level, view corners, queues — unread here */
    struct hazard_display_row far *display; /* +0x13b screen/terrain grid pointer */
};

/* Kind-0x42 record; its handler word is retargeted. */
struct hazard_kind42 {
    void far *next;                       /* +0x00 chain link */
    void far *previous;                   /* +0x04 backward link */
    unsigned int kind;                    /* +0x08 record kind */
    int handler;                          /* +0x0a handler table index */
};

/* Kind-0x55 (concealment) record; kind and tag are wiped. */
struct hazard_kind55 {
    void far *next;                       /* +0x00 chain link */
    void far *previous;                   /* +0x04 backward link */
    int kind;                             /* +0x08 record kind */
    unsigned int handler;                 /* +0x0a handler table index */
    unsigned int flags;                   /* +0x0c attach flags */
    int tag;                              /* +0x0e second identifier */
};

extern unsigned char actor_detach_error;
extern unsigned char nd003a;
extern unsigned char display_mode;
#define shared_hazard_state \
    (*(struct hazard_shared_state far *)QMAJIK_GAME_DATA_BASE)
#define hazard_cell_heads \
    (*(struct hazard_record far * far * far *)&actor_detach_error)
#define hazard_definitions \
    ((struct hazard_definition far * far * far)(&nd003a + 16765U))
#define hazard_row_scale \
    (*(unsigned int far *)(&display_mode + 26U))
#define hazard_column_scale \
    (*(unsigned int far *)(&display_mode + 50U))

/* Disarm the hazard on the square: find the floor record whose kind
   glyph is '^' or that carries a kind-0x56 effect, retarget its
   kind-0x42 record's handler to 0x79, wipe its kind-0x55 concealment
   record, then redraw the square (immediately when in view, otherwise
   just marked changed).  The record far pointer in the first two words
   is unused. */
int clear_map_hazard(int record_offset, int record_segment,
                     register int row, register int column)
{
    struct hazard_record far *record;
    void far *found;

    record = hazard_cell_heads[
        shared_hazard_state.cells[row].cells[column].list_index];
    while (record != 0) {
        if (hazard_definitions[record->category][record->subtype].glyph == '^' ||
            find_record_by_key_8(record->records, 0x56) != 0) {
            if ((found = find_record_by_key_8(record->records, 0x42)) != 0)
                ((struct hazard_kind42 far *)found)->handler = 0x79;

            found = find_record_by_key_8(record->records, 0x55);
            if (found != 0) {
                ((struct hazard_kind55 far *)found)->kind = 0;
                ((struct hazard_kind55 far *)found)->tag = 0;
            }

            shared_hazard_state.display[row].cells[column].glyph =
                map_cell_glyph(row, column) & 0xff;
            if (position_is_in_view(row, column) != 0) {
                moveto(
                    (row - shared_hazard_state.view_row + 1) *
                        hazard_row_scale,
                    (column - shared_hazard_state.view_column + 1) *
                        hazard_column_scale);
                shared_hazard_state.output_glyph =
                    shared_hazard_state.display[row].cells[column].glyph;
                draw_game_text(0, &shared_hazard_state.output_glyph);
            }
            shared_hazard_state.display[row].cells[column].flags |= 1;
            return 0;
        }
        record = record->next;
    }
    return 1;
}


#undef hazard_column_scale
#undef hazard_row_scale
#undef hazard_definitions
#undef hazard_cell_heads
#undef shared_hazard_state
