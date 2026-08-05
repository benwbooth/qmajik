#include "gstate.h"
/* Blanked screen-cell glyph reconstruction recovered from MAJIK.EXE. */

/* One 8-byte grid entry (recomp/NAMING-catalog.md section 9). */
struct mapchar_cell {
    unsigned int floor_list;            /* +0x00: slot in the floor-list table (0x40ACA) */
    unsigned int creature_slot;         /* +0x02: slot in the creature-list table (0x40ACE) */
    unsigned int record_list;           /* +0x04: slot in the record-list table (0x40AD2) */
    int terrain;                        /* +0x06: 2 solid, 3 doorway/uncarved, 6 plain, 8 wall/carved */
};

struct mapchar_row {
    struct mapchar_cell cells[QMAJIK_MAP_COLUMNS];
};

/* One screen cell: glyph plus change/seen flag bits. */
/*
 * View of the game-state block at DS 4057 (flat 0x40570); offsets follow
 * recomp/NAMING-catalog.md section 11.  The draw-through glyph byte, the
 * grid, the view corner and the screen grid are read here.
 */
struct mapchar_shared_state {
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
    struct mapchar_row far *grid;       /* +0x108: the 100x50 grid of 8-byte squares */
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

/* One 11-byte kind-glyph entry; only the glyph byte is read here. */
struct mapchar_terrain_definition {
    unsigned char glyph;
    unsigned char rest[10];             /* rest of the eleven-byte entry, not read here */
};

#define shared_mapchar_state \
    (*(struct mapchar_shared_state far *)QMAJIK_GAME_DATA_BASE)
extern unsigned char item_definition_data;
/* Kind-indexed 11-byte glyph entries at item_definition_data+16578 (flat 0x44BA2). */
#define mapchar_terrain_definitions \
    ((struct mapchar_terrain_definition far *)(&item_definition_data + 16578U))
extern unsigned char video_class;
/* video_class is the video-class byte at flat 0x522B1; 42 bytes past it
   sits the inner colour word (0x522DB) walls are drawn in. */
#define mapchar_inner_colour \
    (*(int far *)(&video_class + 42U))
extern int map_cell_glyph();
#ifndef QMAJIK_COMBAT_TRANSLATION_UNIT
extern int mapchar_special_cell(int row, int column);
#endif
extern int position_is_in_view();
extern int moveto();
extern int draw_game_text();
/* The square's pixel steps across (0x522CB) and down (0x522E3). */
#define mapchar_step_across \
    (*(unsigned int far *)(&video_class + 26U))
#define mapchar_step_down \
    (*(unsigned int far *)(&video_class + 50U))

/* Rebuild a blanked screen cell: when the square's screen glyph is a
   space, restore it -- a wall glyph (0xdb) drawn in the inner colour is
   kept, anything else takes its terrain kind's glyph from the glyph-entry
   table.  Kind-3 squares still showing a wall stay blank while their
   whole neighbourhood is kind 3 (mapchar_special_cell resolves to
   map_neighborhood_is_walled in this unit).  On-view squares are redrawn
   in place; off-view ones only marked changed. */
int refresh_empty_mapchar(int actor_context, int action_record_context,
                          register int row, register int column)
{
    int terrain;
    int glyph_word;

    if (shared_mapchar_state.display[row].cells[column].glyph == ' ') {
        terrain =
            shared_mapchar_state.grid[row].cells[column].terrain;
        glyph_word = map_cell_glyph(row, column);
        if ((terrain != 3 && glyph_word != 0xdb) ||
            mapchar_special_cell(row, column) == 0) {
            /* glyph in the low byte, its attribute in the high byte */
            if ((glyph_word & QMAJIK_LOW_BYTE_MASK) == 0xdb &&
                (glyph_word >> 8) == mapchar_inner_colour) {
                shared_mapchar_state.display[row].cells[column].glyph =
                    glyph_word & QMAJIK_LOW_BYTE_MASK;
            } else {
                shared_mapchar_state.display[row].cells[column].glyph =
                    mapchar_terrain_definitions[terrain].glyph;
            }
            if (position_is_in_view(row, column)) {
                /* rows step across the screen, columns step down */
                moveto(
                    (row - shared_mapchar_state.view_top + 1) *
                        mapchar_step_across,
                    (column - shared_mapchar_state.view_left + 1) *
                        mapchar_step_down);
                shared_mapchar_state.output_glyph =
                    shared_mapchar_state.display[row].cells[column].glyph;
                draw_game_text(0, &shared_mapchar_state.output_glyph);
            } else {
                shared_mapchar_state.display[row].cells[column].flags |= 1;
            }
        }
    }
    return 0;
}
