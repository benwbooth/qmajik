#include "gstate.h"
/* Drifting field-record decay and wander recovered from MAJIK.EXE. */

/* Partial pool-record view of the drifting field record. */
struct drift_record {
    struct drift_record far *next;      /* +0x00 */
    struct drift_record far *previous;  /* +0x04 */
    unsigned int kind;                  /* +0x08 */
    unsigned int handler;               /* +0x0a */
    int flags;                          /* +0x0c: 0x80 = freed record */
    unsigned int tag;                   /* +0x0e */
    int strength;                       /* +0x10 */
    int magnitude;                      /* +0x12: remaining strength */
};

/* Its kind-0x47 position child; the magnitude packs row<<8|column. */
struct drift_position {
    struct drift_position far *next;    /* +0x00 */
    struct drift_position far *previous; /* +0x04 */
    unsigned int kind;                  /* +0x08: 0x47 */
    unsigned int handler;               /* +0x0a */
    unsigned int flags;                 /* +0x0c */
    unsigned int tag;                   /* +0x0e */
    int strength;                       /* +0x10 */
    int packed_position;                /* +0x12: row<<8|column */
};

/* One 8-byte grid entry (recomp/NAMING-catalog.md section 9). */
struct drift_cell {
    unsigned int floor_list;            /* +0x00: slot in the floor-list table (0x40ACA) */
    unsigned int creature_slot;         /* +0x02: slot in the creature-list table (0x40ACE) */
    unsigned int record_list;           /* +0x04: slot in the record-list table (0x40AD2) */
    int terrain;                        /* +0x06: 2 solid, 3 doorway/uncarved, 6 plain, 8 wall/carved */
};

struct drift_row {
    struct drift_cell cells[QMAJIK_MAP_COLUMNS];
};

/* One screen cell: glyph plus change/seen flag bits. */
/*
 * View of the game-state block at DS 4057 (flat 0x40570); offsets follow
 * recomp/NAMING-catalog.md section 11.  The grid pointer at +0x108 and the
 * screen grid pointer at +0x13b are read here.
 */
struct drift_shared_state {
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
    struct drift_row far *grid;         /* +0x108: the 100x50 grid of 8-byte squares */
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
    qmajik_display_grid_row far *display; /* +0x13b: the screen cell grid */
};

/* "dcl"/"dcl2": leftover debug markers for a missing position child. */
static char drift_missing_position[] = "dcl";
static char drift_missing_new_position[] = "dcl2";

#define shared_drift_state \
    (*(struct drift_shared_state far *)QMAJIK_GAME_DATA_BASE)
extern unsigned char movement_and_startup_data;
/* The per-direction step tables (0x40580/0x40594), the same pair gameutil.c
   reaches as direction_columns/direction_rows. */
#define drift_column_delta ((int far *)(&movement_and_startup_data - 20))
#define drift_row_delta ((int far *)(&movement_and_startup_data))
extern int random_below();
extern void far * find_record_by_kind();
extern int unlink_cell_link();
extern int free_record_chain();
extern int position_in_bounds();
extern int add_node_chain_to_cell();
extern int write_message_line();

/* One tick of a drifting field (gas cloud style): on most rolls it loses a
   third of its magnitude plus one -- under two it is unlinked, recycled and
   its square marked changed -- and it usually also drifts one step in a
   random direction (numpad die, 5 = stay), refused off-map squares and
   terrain kinds 3 and 8, repacking its position child when it moves.
   Answers 1 when the record is gone. */
int update_decaying_record(struct drift_record far *record)
{
    struct drift_position far *position;
    int new_row;
    int new_column;
    int direction;
    int terrain_kind;
    register int row;
    register int column;

    if (record->flags == QMAJIK_RECORD_FREED)
        return 1;
    if (random_below(20) >= 2) {
        record->magnitude = record->magnitude - record->magnitude / 3 - 1;
        /* kind 0x47: the field's position child */
        if ((position = find_record_by_kind(record, 0x47)) == 0) {
            write_message_line(drift_missing_position);
            return 1;
        }

        row = position->packed_position >> 8;
        column = position->packed_position & QMAJIK_LOW_BYTE_MASK;
        if (record->magnitude < 2) {
            unlink_cell_link(record, row, column);
            free_record_chain(record);
            shared_drift_state.display[row].cells[column].flags |= 1;
            return 1;
        }

        if (random_below(20) < 15) {
            do {
                direction = random_below(9);
            } while (direction == QMAJIK_DIRECTION_CENTER);
            new_row = drift_row_delta[direction] + row;
            new_column = drift_column_delta[direction] + column;
            if (position_in_bounds(new_row, new_column) != 0) {
                terrain_kind =
                    shared_drift_state.grid[new_row]
                        .cells[new_column]
                        .terrain;
                if (terrain_kind != 3 && terrain_kind != 8) {
                    unlink_cell_link(record, row, column);
                    shared_drift_state.display[row]
                        .cells[column]
                        .flags |= 1;
                    add_node_chain_to_cell(new_row, new_column, record);
                    shared_drift_state.display[new_row]
                        .cells[new_column]
                        .flags |= 1;
                    if ((position =
                             find_record_by_kind(record, 0x47)) == 0) {
                        write_message_line(drift_missing_new_position);
                        return 1;
                    }
                    position->packed_position =
                        new_row << 8 | new_column;
                }
            }
        }
    }
    return 0;
}
