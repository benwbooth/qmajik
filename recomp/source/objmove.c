#include "gstate.h"
/* The move-object command recovered from MAJIK.EXE. */

/* Partial creature-record view of the mover (49 bytes; recomp/NAMING.md). */
struct move_actor {
    struct move_actor far *next;        /* +0x00 */
    struct move_actor far *previous;    /* +0x04 */
    void far *effects;                  /* +0x08: the creature's own effect chain */
    unsigned int flags;                 /* +0x0c: header flags word */
    unsigned int tag;                   /* +0x0e: second identifier */
    struct move_actor far *quarry;      /* +0x10: what it has fixed on */
    void far *stats;                    /* +0x14: 28-byte stats block */
    void far *inventory;                /* +0x18: pack chain */
    void far *equipment_slots;          /* +0x1c: sixteen slot pointers */
    int allocator_cleared_words[QMAJIK_ALLOCATOR_CLEARED_WORDS];                 /* +0x20 allocator-cleared words; no gameplay reader recovered */
    int stored_moves;                   /* +0x24: banked turn credit; the command's cost lands here */
    unsigned char variant;              /* +0x26 */
    unsigned char kind_index;           /* +0x27 */
    unsigned char level;                /* +0x28 */
    unsigned char armour;               /* +0x29 */
    unsigned char shield;               /* +0x2a */
    unsigned char row;                  /* +0x2b: the square it stands on */
    unsigned char column;               /* +0x2c */
};

/*
 * Partial item-family view of the thing being moved: grade at +0x0c, the
 * square it lies on at +0x0d/+0x0e.
 */
struct movable_record {
    struct movable_record far *next;    /* +0x00 */
    struct movable_record far *previous; /* +0x04 */
    int level;                          /* +0x08 */
    unsigned char quality;              /* +0x0a */
    unsigned char appearance;           /* +0x0b */
    unsigned char grade;                /* +0x0c: start_item_flight divides by it */
    unsigned char row;                  /* +0x0d: the square it lies on */
    unsigned char column;               /* +0x0e */
};

/* One 8-byte grid entry (recomp/NAMING-catalog.md section 9). */
struct move_map_cell {
    unsigned int floor_list;            /* +0x00: slot in the floor-list table (0x40ACA) */
    unsigned int creature_slot;         /* +0x02: slot in the creature-list table (0x40ACE) */
    unsigned int record_list;           /* +0x04: slot in the record-list table (0x40AD2) */
    unsigned int terrain;               /* +0x06: the square's kind word */
};

typedef struct move_map_cell move_map_row[QMAJIK_MAP_COLUMNS];

/*
 * View of the game-state block at DS 4057 (flat 0x40570); offsets follow
 * recomp/NAMING-catalog.md section 11.  The grid, the acting creature at
 * +0x135 and the hero at +0x143 are read here.
 */
struct move_shared_state {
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
    move_map_row far *grid;             /* +0x108: the 100x50 grid of 8-byte squares */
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
    struct move_actor far *current_actor; /* +0x135: the creature whose turn is running
                                             -- NOT the +0x143 hero below */
    int message_line;                   /* +0x139: which message line is next */
    void far *screen;                   /* +0x13b: glyph+flag cell grid, 50 per row */
    void far *live_creatures;            /* +0x13f: head of the live-creature chain */
    struct move_actor far *hero;        /* +0x143: the hero */
};

#define move_shared \
    (*(struct move_shared_state far *)QMAJIK_GAME_DATA_BASE)
extern unsigned char floor_list_table;
/* &floor_list_table anchors the list-table region: +0 is the pointer to
   the floor-list table (0x40ACA), whose slots head each square's chain of
   lying records. */
#define move_object_lists \
    (*(struct movable_record far * far * far *)&floor_list_table)
extern struct movable_record far *find_random_nearby_object(
    unsigned far *row, unsigned far *column);
extern int detach_object_chain();
extern int write_message_line();
extern int resolve_record_position();
#ifndef QMAJIK_COMBAT_TRANSLATION_UNIT
extern int create_move_effect(struct move_actor far *actor,
                              struct movable_record far *record,
                              int row, int column);
extern int move_actor_minimum_value(struct move_actor far *actor);
#endif

static char message_what_object[] = "what object?";
static char message_aborted[] = "aborted";
static char message_no_object[] = "no object there";
char message_move_where[] = "move where?";

/* The move-object command.  A creature that is not the hero grabs a random
   object near its quarry and flings it at the quarry's square (the fling
   is start_item_flight in this unit), paying its pace into its stored
   moves.  The hero is prompted for an object square and a destination;
   the first lying record there is detached (position preserved across the
   detach) and flung likewise.  Answers 1 when a command was spent. */
int move_selected_object(void)
{
    unsigned far *row_pointer;
    unsigned far *column_pointer;
    unsigned row;
    unsigned column;
    unsigned old_row;
    unsigned old_column;
    struct movable_record far *record;

    row_pointer = &row;
    column_pointer = &column;

    if (move_shared.current_actor != move_shared.hero) {
        if (move_shared.current_actor->quarry == 0)
            return 0;
        *row_pointer = move_shared.current_actor->quarry->row;
        *column_pointer = move_shared.current_actor->quarry->column;
        record = find_random_nearby_object(row_pointer, column_pointer);
        if (record == 0)
            return 0;
        /* hold the position across the detach, which clears it */
        row = record->row;
        column = record->column;
        detach_object_chain(record);
        record->row = row;
        record->column = column;
        create_move_effect(move_shared.current_actor, record,
                           move_shared.current_actor->quarry->row,
                           move_shared.current_actor->quarry->column);
        move_shared.current_actor->stored_moves +=
            move_actor_minimum_value(move_shared.current_actor);
        goto command_succeeded;
    }

    write_message_line(message_what_object);
    *row_pointer = move_shared.current_actor->row;
    *column_pointer = move_shared.current_actor->column;
    if (resolve_record_position(move_shared.current_actor,
                              row_pointer, column_pointer) == 0)
        goto command_aborted;

    record = move_object_lists[move_shared.grid[*row_pointer][*column_pointer]
                                   .floor_list];
    if (record == 0) {
        write_message_line(message_no_object);
        goto command_succeeded;
    }

    old_row = *row_pointer;
    old_column = *column_pointer;
    write_message_line(message_move_where);
    if (resolve_record_position(move_shared.current_actor,
                              row_pointer, column_pointer) == 0) {
command_aborted:
        write_message_line(message_aborted);
        return 0;
    }

    detach_object_chain(record);
    record->row = old_row;
    record->column = old_column;
    create_move_effect(move_shared.current_actor, record,
                       *row_pointer, *column_pointer);

command_succeeded:
    return 1;
}
