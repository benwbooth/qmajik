#include "maptypes.h"
/* Direction-sensitive scrolling-view adjustment recovered from MAJIK.EXE (MAJIK+0x570A). */

enum viewport_scroll_rule {
    VIEWPORT_CENTER_DIVISOR = 2,
    VIEWPORT_REDRAW_MODE = 0,
    VIEWPORT_REDRAWN = 1,
    VIEWPORT_UNCHANGED = 0
};

/* One 8-byte grid entry; only the creature-list slot is read here. */
typedef qmajik_index_cell viewport_row_cells[QMAJIK_MAP_COLUMNS];

/* Creature record view; only its square matters here. */
struct viewport_actor {
    struct viewport_actor far *next;
    struct viewport_actor far *previous;
    void far *effects;               /* +0x08 */
    unsigned int flags_word;         /* +0x0c */
    unsigned int tag;                /* +0x0e */
    void far *quarry;                /* +0x10 */
    void far *stats;                 /* +0x14 */
    int cleared_on_reuse[QMAJIK_ALLOCATOR_CLEARED_WORDS];
                                      /* +0x18: allocator-cleared words */
    void far *slots;                 /* +0x1c */
    void far *pending_action;        /* +0x20 */
    int stored_moves;                /* +0x24 */
    unsigned char variant;           /* +0x26 */
    unsigned char kind_index;        /* +0x27 */
    unsigned char level;             /* +0x28 */
    unsigned char armour;            /* +0x29 */
    unsigned char shield;            /* +0x2a */
    unsigned char row;               /* +0x2b: the square it stands on */
    unsigned char column;            /* +0x2c */
};

#ifdef QMAJIK_GAME_INITIALIZATION_DATA_LAYOUT
#define viewport_column_span (*(int near *)QMAJIK_GAME_DATA_ADDRESS(12))
#define viewport_row_span (*(int near *)QMAJIK_GAME_DATA_ADDRESS(14))
#define viewport_cells (*(viewport_row_cells far * near *)QMAJIK_GAME_DATA_ADDRESS(264))
#define viewport_row (*(int near *)QMAJIK_GAME_DATA_ADDRESS(276))
#define viewport_column (*(int near *)QMAJIK_GAME_DATA_ADDRESS(278))
#define previous_viewport_row (*(int near *)QMAJIK_GAME_DATA_ADDRESS(297))
#define previous_viewport_column (*(int near *)QMAJIK_GAME_DATA_ADDRESS(299))
#else
int viewport_column_span;        /* 0x4057C: columns the view shows (16) */
int viewport_row_span;           /* 0x4057E: rows the view shows (24) */
viewport_row_cells far *viewport_cells;  /* 0x40678: the 100x50 grid */
int viewport_row;                /* 0x40684: first map row the view shows */
int viewport_column;             /* 0x40686: first map column the view shows */
int previous_viewport_row;       /* 0x40699: last-drawn view corner */
int previous_viewport_column;    /* 0x4069B */
#endif

/* The creature-list table at image 0x40ACE (a public in CELLDATA.C). */
extern struct viewport_actor far * far *creature_list_table;
#ifdef QMAJIK_VIEW_TRANSLATION_UNIT
/* coreutil.c's clamp_panel_row caps at 34 (50 - 16 columns) and
   clamp_panel_column at 76 (100 - 24 rows): the names are swapped
   there, so the aliases straighten them. */
#define clamp_viewport_column clamp_panel_row
#define clamp_viewport_row clamp_panel_column
#else
extern int clamp_viewport_column(int column);
extern int clamp_viewport_row(int row);
#endif
/* MAJIK+0x570A: after the creature at (row, column) moves with the given
   arrow-key code, scrolls the view when it stands within `margin`
   squares of the edge it is moving toward, or recentres outright when
   it left the view. Answers 1 when the view was redrawn. The style
   argument is never read. */
int adjust_scrolling_view(int row, int column, register int direction,
                          register int margin,
                          unsigned char display_style)
{
    int column_near_edge;
    int column_far_edge;
    int row_far_edge;
    int row_near_edge;
    struct viewport_actor far *focus_creature;

    focus_creature = creature_list_table[
        viewport_cells[row][column].creature];
    if (record_is_in_view(focus_creature) == 0) {
        viewport_row =
            focus_creature->row - QMAJIK_VIEW_ROWS / VIEWPORT_CENTER_DIVISOR;
        viewport_column =
            focus_creature->column -
            QMAJIK_VIEW_COLUMNS / VIEWPORT_CENTER_DIVISOR;
        viewport_column = clamp_viewport_column(viewport_column);
        viewport_row = clamp_viewport_row(viewport_row);
        goto redraw_viewport;
    }

    column_near_edge = viewport_column + margin;
    column_far_edge = viewport_column + viewport_column_span - margin;
    row_far_edge = viewport_row + viewport_row_span - margin;
    row_near_edge = viewport_row + margin;

    if (column >= column_far_edge &&
        (direction == QMAJIK_KEY_DOWN || direction == QMAJIK_KEY_END ||
         direction == QMAJIK_KEY_PAGE_DOWN)) {
        viewport_column =
            viewport_column + viewport_column_span -
            margin * QMAJIK_SCROLL_STEP;
        viewport_column =
            QMAJIK_MAP_COLUMNS -
                        viewport_column_span / VIEWPORT_CENTER_DIVISOR <
                    viewport_column
                ? QMAJIK_MAP_COLUMNS -
                      viewport_column_span / VIEWPORT_CENTER_DIVISOR
                : viewport_column;
        if (previous_viewport_column != viewport_column)
            goto redraw_viewport;
    }
    if (column <= column_near_edge &&
        (direction == QMAJIK_KEY_UP || direction == QMAJIK_KEY_HOME ||
         direction == QMAJIK_KEY_PAGE_UP)) {
        viewport_column = margin * QMAJIK_SCROLL_STEP +
                          (viewport_column - viewport_column_span);
        viewport_column = clamp_viewport_column(viewport_column);
        if (previous_viewport_column != viewport_column)
            goto redraw_viewport;
    }
    if (row >= row_far_edge &&
        (direction == QMAJIK_KEY_PAGE_UP ||
         direction == QMAJIK_KEY_RIGHT ||
         direction == QMAJIK_KEY_PAGE_DOWN)) {
        viewport_row = viewport_row + viewport_row_span -
                       margin * QMAJIK_SCROLL_STEP;
        viewport_row =
            QMAJIK_MAP_ROWS - viewport_row_span / VIEWPORT_CENTER_DIVISOR <
                    viewport_row
                ? QMAJIK_MAP_ROWS -
                      viewport_row_span / VIEWPORT_CENTER_DIVISOR
                : viewport_row;
        if (previous_viewport_row != viewport_row)
            goto redraw_viewport;
    }
    if (row <= row_near_edge &&
        (direction == QMAJIK_KEY_LEFT || direction == QMAJIK_KEY_HOME ||
         direction == QMAJIK_KEY_END)) {
        viewport_row = margin * QMAJIK_SCROLL_STEP +
                       (viewport_row - viewport_row_span);
        viewport_row = clamp_viewport_row(viewport_row);
        if (previous_viewport_row != viewport_row) {
redraw_viewport:
            redraw_map_viewport(viewport_row, viewport_column,
                                VIEWPORT_REDRAW_MODE);
            return VIEWPORT_REDRAWN;
        }
    }
    return VIEWPORT_UNCHANGED;
}
