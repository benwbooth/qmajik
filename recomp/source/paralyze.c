#include "gstate.h"
/* Continuing paralyzation update recovered from MAJIK.EXE. */

/* Partial view of a creature record (catalog section 3). */
struct paralyzed_actor {
    struct paralyzed_actor far *next;     /* +0x00: pool-record chain */
    struct paralyzed_actor far *previous; /* +0x04 */
    void far *effects;                    /* +0x08: the creature's effect chain */
    void far *target;                     /* +0x0c: actor link (chase target) */
    void far *quarry;                     /* +0x10: what it has fixed on */
    void far *stats;                      /* +0x14: 28-byte stats/kind block */
    void far *inventory;                /* +0x18 carried-item chain */
    void far *slots;                      /* +0x1c: sixteen equipment-slot pointers */
    int allocator_cleared_words[QMAJIK_ALLOCATOR_CLEARED_WORDS];                /* +0x20 allocator-cleared words; no gameplay reader recovered */
    int stored_moves;                     /* +0x24: banked turn credit; paid while held */
    unsigned char variant;                /* +0x26: variant template index */
    unsigned char kind_index;             /* +0x27: creature-kind index */
    unsigned char level;                  /* +0x28 */
    unsigned char armour;                 /* +0x29 */
    unsigned char shield;                 /* +0x2a */
    unsigned char row;                    /* +0x2b: the square it stands on */
    unsigned char column;                 /* +0x2c */
    unsigned char state_flags;            /* +0x2d: hunting/asleep/confused/... bits */
    unsigned char glyph;                  /* +0x2e: display code */
};

/* Effect record whose magnitude carries the paralyzation strength. */
struct paralyzation_source {
    struct paralyzation_source far *next;     /* +0x00: pool-record chain */
    struct paralyzation_source far *previous; /* +0x04 */
    int kind;                                 /* +0x08: record kind */
    int handler;                              /* +0x0a: handler-table index */
    int flags;                                /* +0x0c: word the event pump dispatches on */
    int tag;                                  /* +0x0e: second identifier */
    int strength;                             /* +0x10 */
    int amount;                               /* +0x12: magnitude - the paralyzation strength */
};

/*
 * Partial view of the game-state block at the DGROUP base (flat 0x40570);
 * offsets and names follow recomp/NAMING-catalog.md section 11.  Only the
 * hero pointer is read here.
 */
struct paralyzation_shared_state {
    unsigned char dgroup_head[10];      /* bytes ahead of the first C data object (gstate.h) */
    unsigned int chosen_rubble_glyph;   /* +0x0a: the chosen rubble glyph as a word */
    int view_width;                     /* +0x0c: map-view squares across */
    int view_height;                    /* +0x0e: map-view squares down */
    int column_steps[QMAJIK_DIRECTION_TABLE_ENTRIES];               /* +0x10: per-direction column deltas */
    int row_steps[QMAJIK_DIRECTION_TABLE_ENTRIES];                  /* +0x24: per-direction row deltas */
    int direction_pairs[QMAJIK_DIRECTION_PAIR_WORDS];            /* +0x38: direction-walk word pairs (see gridcalc.c) */
    char glyph_echo[2];                 /* +0x60: one-character string glyphs are drawn through */
    int glyph_help_prefix_words[5];            /* +0x62: ten-byte help-table prefix after the glyph word */
    int map_showing;                    /* +0x6c: zero until the dungeon view is on screen */
    char far *help_and_message_pointers[36];          /* +0x6e: help pointers and message-string storage */
    int help_and_message_tail_word;                /* +0xfe: final word in the help/message storage region */
    void far *run_image;                /* +0x100: run image / wipe tile */
    void far *region_buffer;            /* +0x104 */
    void far *grid;                     /* +0x108: the 100x50 grid of 8-byte entries */
    void far *reserved_runtime_pointer;     /* +0x10c: mapped pointer slot; no reader recovered */
    void far *wipe_image;               /* +0x110: saved square image the view is repaired with */
    int view_top;                       /* +0x114: map corner the view shows */
    int view_left;                      /* +0x116 */
    char view_transition_state[QMAJIK_VIEW_TRANSITION_STATE_BYTES];   /* +0x118: view transition words through scroll margin */
    int game_clock;                     /* +0x11e: the turn counter */
    int dungeon_level;                  /* +0x120 */
    char event_allocator_state[QMAJIK_EVENT_ALLOCATOR_STATE_BYTES];   /* +0x122: event free-list head and allocator state */
    int shown_top;                      /* +0x129: last-drawn view corner */
    int shown_left;                     /* +0x12b */
    char event_queue_prefix[QMAJIK_EVENT_QUEUE_STATE_BYTES];      /* +0x12d: state immediately before the event-queue head */
    void far *event_queue;              /* +0x131: event/holder list head */
    void far *focus_actor;              /* +0x135: actor the running action applies to */
    int message_line;                   /* +0x139: which message line is next */
    void far *screen_cells;             /* +0x13b: the drawn character grid */
    long creatures_alive;               /* +0x13f */
    struct paralyzed_actor far *hero;   /* +0x143: the hero (player) pointer */
};

#define shared_paralyzation_state \
    (*(struct paralyzation_shared_state far *)QMAJIK_GAME_DATA_BASE)
extern int set_record_state();
extern int write_message_line();
extern long find_visible_actor();
extern int random_below();
extern void far *find_record_by_kind();
extern int detach_and_free_effect();
extern int pace_after_effects();
extern int record_is_in_view();
extern int adjust_scrolling_view(int row, int column, int direction,
                                 int mode, unsigned char glyph);
extern int refresh_actor_view_edges();

#ifndef QMAJIK_NATIVE_DATA_STAT
char paralyzation_player_message[] = "you are still paralyzed";
char paralyzation_actor_message[] = "it is still paralyzed";
char paralyzation_resist_player[] = "you resist paralyzation!";
char paralyzation_resist_actor[] = "it resists paralyzation!";
#endif

/* One held turn: report the paralysis (or, for a visible monster, six
   times in twenty), let an actor carrying a kind-0x5e effect shake it off
   six times in ten, charge the held actor a move's worth of turn credit,
   and keep a paralyzed hero's view scrolled and refreshed. */
int update_paralyzed_actor(struct paralyzed_actor far *actor,
                           struct paralyzation_source far *source)
{
    set_record_state(actor, 1);
    if (shared_paralyzation_state.hero == actor) {
        write_message_line(paralyzation_player_message);
    } else if (find_visible_actor(
                   shared_paralyzation_state.hero->row,
                   shared_paralyzation_state.hero->column,
                   actor->row, actor->column) != 0L &&
               random_below(20) < 6) {
        write_message_line(paralyzation_actor_message);
    }

    if (find_record_by_kind(actor->effects, 0x5e) != 0 &&
        random_below(10) < 6) {
        if (shared_paralyzation_state.hero == actor) {
            write_message_line(paralyzation_resist_player);
        } else if (find_visible_actor(
                       shared_paralyzation_state.hero->row,
                       shared_paralyzation_state.hero->column,
                       actor->row, actor->column) != 0L) {
            write_message_line(paralyzation_resist_actor);
        }
        detach_and_free_effect(actor, source);
    }

    actor->stored_moves += pace_after_effects(actor);
    if (shared_paralyzation_state.hero == actor) {
        if (record_is_in_view(shared_paralyzation_state.hero) ==
            0) {
            adjust_scrolling_view(actor->row, actor->column,
                                    source->amount, 4,
                                    actor->glyph);
        }
        refresh_actor_view_edges(shared_paralyzation_state.hero);
    }
    return 1;
}
