#include "maptypes.h"
/* Scrolling map viewport redraw recovered from MAJIK.EXE (REDRAW_VIEW, MAJIK+0x59E6). */

/* One terrain cell: the drawn glyph and its change/seen flags. */
/* Partial view of the game-state block at flat 0x40570
   (recomp/NAMING.md section "Game-state block"). */
struct viewdraw_state {
    unsigned char data_group_head[10]; /* 0x40570: bytes ahead of the first C object */
    int chosen_rubble_glyph;           /* 0x4057A */
    int view_columns;                  /* 0x4057C: columns the view shows (16) */
    int view_rows;                     /* 0x4057E: rows the view shows (24) */
    int column_steps[QMAJIK_DIRECTION_TABLE_ENTRIES];              /* 0x40580: per-direction column steps */
    int row_steps[QMAJIK_DIRECTION_TABLE_ENTRIES];                 /* 0x40594: per-direction row steps */
    char direction_pairs[QMAJIK_DIRECTION_PAIR_BYTES];          /* 0x405A8: rest of movement_and_startup_data's direction words */
    unsigned char glyph_text;          /* 0x405D0: one-character glyph draw string */
    char help_and_messages[0x9f];      /* 0x405D1: help-entry pointers and strings */
    void far *run_image;               /* 0x40670 */
    void far *region_buffer;           /* 0x40674 */
    void far *grid;                    /* 0x40678: the 100x50 grid */
    void far *reserved_runtime_pointer;   /* 0x4067C: mapped pointer slot; no reader recovered */
    int wipe_image_offset;             /* 0x40680: the wipe-image far pointer, */
    int wipe_image_segment;            /*   pushed word-wise as putimage's image */
    int view_top;                      /* 0x40684: first map row the view shows */
    int view_left;                     /* 0x40686: first map column the view shows */
    char view_transition_words[4];      /* 0x40688: view transition state */
    int scroll_margin;                 /* 0x4068C: view edge margin (4) */
    int game_clock;                    /* 0x4068E: the turn counter */
    int dungeon_level;                 /* 0x40690 */
    unsigned char event_state_byte;    /* 0x40692: event allocator state */
    long spare_event_head;             /* 0x40693: the spare-event list */
    int event_allocator_word;           /* 0x40697: cleared once at startup */
    int shown_top;                     /* 0x40699: last-drawn view corner */
    int shown_left;                    /* 0x4069B */
    char event_queue_prefix[QMAJIK_EVENT_QUEUE_STATE_BYTES];         /* 0x4069D: state before the queue head */
    long event_queue;                  /* 0x406A1: deferred-event queue head */
    long active_actor;                 /* 0x406A5: the record the turn loop is running */
    int message_line;                  /* 0x406A9: which message line is next */
    qmajik_display_grid_row far *terrain;  /* 0x406AB: the glyph/flags terrain grid */
};

#ifdef QMAJIK_GAME_INITIALIZATION_DATA_LAYOUT
#define viewdraw_state (*(struct viewdraw_state near *)QMAJIK_GAME_DATA_ADDRESS(0))
#else
struct viewdraw_state viewdraw_state;
#endif
/* Square pixel steps from the presentation context (0x522CB/0x522E3). */
#define viewdraw_step_across \
    (*(int far *)((unsigned char far *)&video_class + 26U))
#define viewdraw_step_down \
    (*(int far *)((unsigned char far *)&video_class + 50U))

/* Linker anchor for the byte-addressed display-runtime block. */
extern unsigned char video_class;

/* REDRAW_VIEW (MAJIK+0x59E6): draws the view whose top-left map square
   is (source_row_start, source_column_start), erasing with the wipe
   image and skipping squares whose glyph the last-drawn corner already
   shows -- unless force_redraw insists. Map rows run across the screen,
   columns down. */
int redraw_map_viewport(int source_row_start, int source_column_start,
                        int force_redraw)
{
    int end_column;
    int end_row;
    int source_column;
    int source_row;
    int glyph;
    register int row_offset;
    register int column_offset;

    end_column = source_column_start + viewdraw_state.view_columns;
    end_column = end_column > QMAJIK_LAST_MAP_COLUMN ?
                     QMAJIK_LAST_MAP_COLUMN : end_column;
    end_row = source_row_start + viewdraw_state.view_rows;
    end_row = end_row > QMAJIK_LAST_MAP_ROW ?
               QMAJIK_LAST_MAP_ROW : end_row;
    source_column = source_column_start;
    source_row = source_row_start;

    for (row_offset = 0; row_offset < viewdraw_state.view_rows;
         ++row_offset) {
        for (column_offset = 0;
             column_offset < viewdraw_state.view_columns;
             ++column_offset) {
            if (source_row > end_row || source_column > end_column) {
                putimage(
                    (row_offset + 1) * viewdraw_step_across,
                    (column_offset + 1) * viewdraw_step_down,
                    viewdraw_state.wipe_image_offset,
                    viewdraw_state.wipe_image_segment, 0);
            } else {
                glyph = viewdraw_state.terrain[source_row]
                            .cells[source_column].glyph;
                if (glyph != ' ') {
                    if (viewdraw_state.shown_top + row_offset > QMAJIK_LAST_MAP_ROW ||
                        viewdraw_state.shown_left + column_offset >
                            QMAJIK_LAST_MAP_COLUMN ||
                        viewdraw_state
                                .terrain[viewdraw_state.shown_top +
                                         row_offset]
                                .cells[viewdraw_state.shown_left +
                                       column_offset]
                                .glyph != glyph ||
                        force_redraw != 0) {
                        putimage(
                            (row_offset + 1) * viewdraw_step_across,
                            (column_offset + 1) * viewdraw_step_down,
                            viewdraw_state.wipe_image_offset,
                            viewdraw_state.wipe_image_segment, 0);
                        moveto(
                            (row_offset + 1) * viewdraw_step_across,
                            (column_offset + 1) * viewdraw_step_down);
                        viewdraw_state.glyph_text = glyph;
                        draw_game_text(
                            0, &viewdraw_state.glyph_text);
                    }
                } else if (viewdraw_state
                                   .terrain[viewdraw_state.shown_top +
                                            row_offset]
                                   .cells[viewdraw_state.shown_left +
                                          column_offset]
                                   .glyph != ' ') {
                    putimage(
                        (row_offset + 1) * viewdraw_step_across,
                        (column_offset + 1) * viewdraw_step_down,
                        viewdraw_state.wipe_image_offset,
                        viewdraw_state.wipe_image_segment, 0);
                }
            }
            ++source_column;
        }
        source_column = source_column_start;
        ++source_row;
    }
    viewdraw_state.shown_top = viewdraw_state.view_top;
    viewdraw_state.shown_left =
        viewdraw_state.view_left;
    if (force_redraw != 0)
        draw_layered_viewport_border();
    return 0;
}
