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
    void far *stats_spare;                /* +0x18: role unrecorded */
    void far *slots;                      /* +0x1c: sixteen equipment-slot pointers */
    void far *slots_spare;                /* +0x20: role unrecorded */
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
    void far *grid;                     /* +0x108: the 100x50 grid of 8-byte entries */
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
    void far *screen_cells;             /* +0x13b: the drawn character grid */
    long creatures_alive;               /* +0x13f */
    struct paralyzed_actor far *hero;   /* +0x143: the hero (player) pointer */
};

#define shared_paralyzation_state \
    (*(struct paralyzation_shared_state far *)QMAJIK_GAME_DATA_BASE)
extern int select_record_mode();
extern int write_message_line();
extern long find_visible_actor();
extern int random_below();
extern void far *find_record_by_key_8();
extern int remove_actor_effect_chain();
extern int actor_minimum_value();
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
    select_record_mode(actor, 1);
    if (shared_paralyzation_state.hero == actor) {
        write_message_line(paralyzation_player_message);
    } else if (find_visible_actor(
                   shared_paralyzation_state.hero->row,
                   shared_paralyzation_state.hero->column,
                   actor->row, actor->column) != 0L &&
               random_below(20) < 6) {
        write_message_line(paralyzation_actor_message);
    }

    if (find_record_by_key_8(actor->effects, 0x5e) != 0 &&
        random_below(10) < 6) {
        if (shared_paralyzation_state.hero == actor) {
            write_message_line(paralyzation_resist_player);
        } else if (find_visible_actor(
                       shared_paralyzation_state.hero->row,
                       shared_paralyzation_state.hero->column,
                       actor->row, actor->column) != 0L) {
            write_message_line(paralyzation_resist_actor);
        }
        remove_actor_effect_chain(actor, source);
    }

    actor->stored_moves += actor_minimum_value(actor);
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
