#include "gstate.h"
/* Cell light-amount record updates recovered from MAJIK.EXE. */

/* Effect record whose magnitude carries the light amount to apply
   (pool-record header, recomp/NAMING-catalog.md section 1). */
struct source_record {
    struct source_record far *next;     /* +0x00: pool-record chain */
    struct source_record far *previous; /* +0x04 */
    int kind;                           /* +0x08: record kind */
    int handler;                        /* +0x0a: handler-table index */
    int flags;                          /* +0x0c: word the event pump dispatches on */
    int tag;                            /* +0x0e: second identifier */
    int strength;                       /* +0x10 */
    unsigned int amount;                /* +0x12: magnitude - the light amount */
};

/* The cell's own light record (kind 0x25), same layout. */
struct amount_record {
    struct amount_record far *next;     /* +0x00: pool-record chain */
    struct amount_record far *previous; /* +0x04 */
    int kind;                           /* +0x08: record kind */
    int handler;                        /* +0x0a: handler-table index */
    int flags;                          /* +0x0c: word the event pump dispatches on */
    int tag;                            /* +0x0e: second identifier */
    int strength;                       /* +0x10 */
    int amount;                         /* +0x12: magnitude - the accumulated light */
};

/* One 8-byte grid entry (catalog section 9). */
struct map_cell {
    int floor_index;      /* +0x00: slot in the owner/floor list table */
    int creature_index;   /* +0x02: slot in the creature list table */
    int object_index;     /* +0x04: slot in the record list table at 0x40ad2 */
    int terrain;          /* +0x06: the position's kind word */
};

typedef struct map_cell map_row[50];

/* One drawn character cell: glyph plus its seen/changed flag byte. */
struct display_cell {
    unsigned char symbol;
    unsigned char flags;
};

typedef struct display_cell display_row[50];

/*
 * Partial view of the game-state block at the DGROUP base (flat 0x40570);
 * offsets and names follow recomp/NAMING-catalog.md section 11.
 */
struct shared_map_state_record {
    unsigned char dgroup_head[10];      /* bytes ahead of the first C data object (gstate.h) */
    unsigned int chosen_rubble_glyph;   /* +0x0a: the chosen rubble glyph as a word */
    int view_width;                     /* +0x0c: map-view squares across */
    int view_height;                    /* +0x0e: map-view squares down */
    int column_steps[10];               /* +0x10: per-direction column deltas */
    int row_steps[10];                  /* +0x24: per-direction row deltas */
    int direction_pairs[20];            /* +0x38: direction-walk word pairs (see gridcalc.c) */
    char glyph_echo[2];                 /* +0x60: one-character string glyphs are drawn through */
    int spare_view_words[5];            /* +0x62: role unrecorded */
    int map_showing;                    /* +0x6c: zero until the dungeon view is on screen */
    char far *state_texts[36];          /* +0x6e: far pointers into the state string block */
    int spare_text_word;                /* +0xfe: role unrecorded */
    void far *run_image;                /* +0x100: run image / wipe tile */
    void far *region_buffer;            /* +0x104 */
    map_row far *map_cells;             /* +0x108: the 100x50 grid of 8-byte entries */
    void far *spare_pointer;            /* +0x10c: role unrecorded */
    void far *wipe_image;               /* +0x110: saved square image the view is repaired with */
    int view_top;                       /* +0x114: map corner the view shows */
    int view_left;                      /* +0x116 */
    char spare_clock_bytes[6];          /* +0x118: role unrecorded */
    int game_clock;                     /* +0x11e: the turn counter */
    int dungeon_level;                  /* +0x120 */
    char spare_level_bytes[7];          /* +0x122: role unrecorded */
    int shown_top;                      /* +0x129: last-drawn view corner */
    int shown_left;                     /* +0x12b */
    char spare_shown_bytes[4];          /* +0x12d: role unrecorded */
    void far *event_queue;              /* +0x131: event/holder list head */
    void far *focus_actor;              /* +0x135: actor the running action applies to */
    int message_line;                   /* +0x139: which message line is next */
    display_row far *display_cells;     /* +0x13b: the drawn character grid */
};

#define shared_map_state \
    (*(struct shared_map_state_record far *)QMAJIK_GAME_DATA_BASE)
extern unsigned char actor_detach_error;
/* The record-list table at 0x40ad2 (the anchor public sits at 0x40aca). */
#define cell_record_lists \
    (*(void far * far * far *)(&actor_detach_error + 8U))
extern void far *find_record_by_key_8();
extern void far *create_word_record();
extern void add_node_chain_to_cell();

/* Raise the square's light record (kind 0x25) by the source's amount,
   creating the record when the square has none, and mark the square
   changed so it is redrawn. */
int add_cell_amount(struct source_record far *source, int row, int column)
{
    struct amount_record far *record;

    shared_map_state.display_cells[row][column].flags |= 1;
    if ((record = find_record_by_key_8(
             cell_record_lists[
                 shared_map_state.map_cells[row][column].object_index],
             0x25)) != 0) {
        record->amount += source->amount;
    } else {
        record = create_word_record(0x25, 0, source->amount, 0, 0);
        add_node_chain_to_cell(row, column, record);
    }
    return 1;
}

/* Lower the square's light record (kind 0x25) by the source's amount;
   a missing record is created holding the negated amount. */
int subtract_cell_amount(struct source_record far *source,
                         int row, int column)
{
    struct amount_record far *record;

    shared_map_state.display_cells[row][column].flags |= 1;
    if ((record = find_record_by_key_8(
             cell_record_lists[
                 shared_map_state.map_cells[row][column].object_index],
             0x25)) != 0) {
        record->amount += source->amount * -1;
    } else {
        record = create_word_record(0x25, 0,
                                    source->amount * -1, 0, 0);
        add_node_chain_to_cell(row, column, record);
    }
    return 1;
}
