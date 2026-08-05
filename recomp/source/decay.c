#include "gstate.h"
/* Positioned field-record decay tick recovered from MAJIK.EXE. */

/*
 * Partial pool-record view: the decaying field record itself, and (via
 * find-by-kind) its kind-0x47 position child, whose magnitude packs the
 * square as row<<8|column.
 */
struct decaying_record {
    struct decaying_record far *next;     /* +0x00 */
    struct decaying_record far *previous; /* +0x04 */
    unsigned int kind;                    /* +0x08 */
    unsigned int handler;                 /* +0x0a */
    int flags;                            /* +0x0c: 0x80 = freed record */
    unsigned int tag;                     /* +0x0e */
    int strength;                         /* +0x10 */
    int magnitude;                        /* +0x12: remaining strength / packed position */
};

/* One screen cell: glyph plus change/seen flag bits. */
/*
 * View of the game-state block at DS 4057 (flat 0x40570); offsets follow
 * recomp/NAMING-catalog.md section 11.  Only the screen grid pointer at
 * +0x13b is read here.
 */
struct decay_shared_state {
    unsigned char dgroup_prefix[10];    /* DGROUP starts ten bytes before its first C object */
    unsigned int chosen_glyph;          /* +0x0a: chosen rubble-glyph word */
    int view_width;                     /* +0x0c */
    int view_height;                    /* +0x0e */
    int column_steps[QMAJIK_DIRECTION_TABLE_ENTRIES];               /* +0x10: per-direction column deltas (0x40580) */
    int row_steps[QMAJIK_DIRECTION_TABLE_ENTRIES];                  /* +0x24: per-direction row deltas (0x40594) */
    unsigned char direction_table_tail[QMAJIK_DIRECTION_PAIR_BYTES]; /* +0x38: remaining direction/path tables */
    unsigned char output_glyph;         /* +0x60: one-character string glyphs are drawn through */
    unsigned char glyph_help_prefix[11];   /* +0x61: glyph terminator and help-table prefix */
    int map_showing;                    /* +0x6c: zero until the dungeon view is on screen */
    unsigned char help_and_message_storage[QMAJIK_HELP_MESSAGE_STORAGE_BYTES]; /* +0x6e: help pointers and message/glyph strings */
    void far *run_image;                /* +0x100 */
    void far *region_buffer;            /* +0x104 */
    void far *grid;                     /* +0x108: the 100x50 grid of 8-byte squares */
    void far *reserved_runtime_pointer;       /* +0x10c: mapped pointer slot; no reader recovered */
    void far *wipe_image;               /* +0x110: saved square image */
    int view_top;                       /* +0x114: map corner the view shows */
    int view_left;                      /* +0x116 */
    unsigned char view_transition_state[QMAJIK_VIEW_TRANSITION_STATE_BYTES]; /* +0x118: view transition words through scroll margin */
    int game_clock;                     /* +0x11e: the turn counter */
    int dungeon_level;                  /* +0x120 */
    unsigned char event_allocator_state[QMAJIK_EVENT_ALLOCATOR_STATE_BYTES]; /* +0x122: event free-list head and allocator state */
    int shown_top;                      /* +0x129: last-drawn corner */
    int shown_left;                     /* +0x12b */
    unsigned char event_queue_prefix[QMAJIK_EVENT_QUEUE_STATE_BYTES];   /* +0x12d: state immediately before the event-queue head */
    void far *holders;                  /* +0x131: event queue / holder list head */
    void far *acting_creature;          /* +0x135: the creature whose turn is running */
    int message_line;                   /* +0x139: which message line is next */
    struct qmajik_display_cell far (*display)[QMAJIK_MAP_COLUMNS]; /* +0x13b: the screen cell grid */
};

#define decay_shared \
    (*(struct decay_shared_state far *)QMAJIK_GAME_DATA_BASE)
extern int random_below();
#ifdef QMAJIK_COMBAT_TRANSLATION_UNIT
extern void far * find_record_by_kind();
#else
extern void far * find_record_by_kind();
#endif
extern int unlink_cell_link();
extern int free_record_chain();
extern int write_message_line();

/* "rda": a leftover debug marker shown if the position child is missing. */
static char missing_position_message[] = "rda";

/* One decay tick for a positioned field record: on most rolls it loses a
   third of its magnitude; fallen under five, it is unlinked from its
   square, recycled, and the square's screen cell marked changed.  Answers
   1 when the record is gone (or was already freed / mispositioned). */
int decay_position_record(struct decaying_record far *record)
{
    struct decaying_record far *position;
    int row;
    int column;

    if (record->flags == QMAJIK_RECORD_FREED)
        return 1;
    if (random_below(20) >= 3) {
        record->magnitude = record->magnitude - record->magnitude / 3;
        /* kind 0x47: the field's position child */
        if ((position = find_record_by_kind(record, 0x47)) == 0) {
            write_message_line(missing_position_message);
            return 1;
        }
        row = position->magnitude >> 8;
        column = position->magnitude & QMAJIK_LOW_BYTE_MASK;
        if (record->magnitude < 5) {
            unlink_cell_link(record, row, column);
            free_record_chain(record);
            decay_shared.display[row][column].flags |= 1;
            return 1;
        }
    }
    return 0;
}
