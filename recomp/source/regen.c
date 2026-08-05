#include "gstate.h"
/* Focus-actor regeneration and feedback recovered from MAJIK.EXE. */

/* Partial view of the 28-byte stats block at creature+0x14 (catalog
   section 4). */
struct regeneration_stats {
    unsigned char stat_copy[QMAJIK_BASE_STAT_COUNT];        /* +0x00: working copies of the six base stats */
    unsigned char stats_base[QMAJIK_BASE_STAT_COUNT];       /* +0x06: the six base stats */
    unsigned char to_hit;              /* +0x0c: seventh stat (to-hit in combat) */
    unsigned char damage;              /* +0x0d: eighth stat (damage in combat) */
    int maximum;                       /* +0x0e: maximum hit points */
    int current;                       /* +0x10: current hit points */
};

/* Partial view of a creature record (catalog section 3). */
struct regeneration_actor {
    struct regeneration_actor far *next;      /* +0x00: pool-record chain */
    struct regeneration_actor far *previous;  /* +0x04 */
    void far *effects;                        /* +0x08: the creature's effect chain */
    void far *target;                         /* +0x0c: actor link (chase target) */
    void far *quarry;                         /* +0x10: what it has fixed on */
    struct regeneration_stats far *stats;     /* +0x14: 28-byte stats/kind block */
    void far *inventory;                    /* +0x18 carried-item chain */
    void far *slots;                          /* +0x1c: sixteen equipment-slot pointers */
    int allocator_cleared_words[QMAJIK_ALLOCATOR_CLEARED_WORDS];                    /* +0x20 allocator-cleared words; no gameplay reader recovered */
    int stored_moves;                         /* +0x24: banked turn credit */
    unsigned char variant;                    /* +0x26: variant template index */
    unsigned char kind_index;                 /* +0x27: creature-kind index */
    unsigned char level;                      /* +0x28: level/10 + 1 points come back a tick */
    unsigned char armour;                     /* +0x29 */
    unsigned char shield;                     /* +0x2a */
    unsigned char row;                        /* +0x2b: the square it stands on */
    unsigned char column;                     /* +0x2c */
};

/*
 * Partial view of the game-state block at the DGROUP base (flat 0x40570);
 * offsets and names follow recomp/NAMING-catalog.md section 11.
 */
struct regeneration_shared_state {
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
    struct regeneration_actor far *focus_actor; /* +0x135: actor the running action applies to */
    int message_line;                   /* +0x139: which message line is next */
    void far *screen_cells;             /* +0x13b: the drawn character grid */
    long creatures_alive;               /* +0x13f */
    struct regeneration_actor far *hero;/* +0x143: the hero (player) pointer */
};

#define shared_regeneration_state \
    (*(struct regeneration_shared_state far *)QMAJIK_GAME_DATA_BASE)
extern long find_visible_actor();
extern int random_below();
extern char far *describe_related_owner();
extern int sprintf();
extern int strcat();
extern int write_message_line();

#ifndef QMAJIK_NATIVE_DATA_STAT
char regeneration_message_buffer[157];
char regeneration_actor_format[] = "the %s ";
char regeneration_actor_suffix[] = "regenerates!";
char regeneration_player_message[] = "you regenerate";
#endif

/* Regenerate the focus actor by level/10 + 1 hit points, capped at its
   maximum; a wounded regenerator is reported six times in ten - "the <x>
   regenerates!" when visible, "you regenerate" for the hero. */
int regenerate_focus_actor(void)
{
    if (shared_regeneration_state.focus_actor !=
            shared_regeneration_state.hero &&
        find_visible_actor(
            shared_regeneration_state.hero->row,
            shared_regeneration_state.hero->column,
            shared_regeneration_state.focus_actor->row,
            shared_regeneration_state.focus_actor->column) != 0L &&
        shared_regeneration_state.focus_actor->stats->current <
            shared_regeneration_state.focus_actor->stats->maximum &&
        random_below(10) < 6) {
        sprintf(
            regeneration_message_buffer, regeneration_actor_format,
            describe_related_owner(shared_regeneration_state.focus_actor));
        strcat(regeneration_message_buffer,
                                    regeneration_actor_suffix);
        write_message_line(regeneration_message_buffer);
    }

    if (shared_regeneration_state.focus_actor ==
            shared_regeneration_state.hero &&
        shared_regeneration_state.focus_actor->stats->current <
            shared_regeneration_state.focus_actor->stats->maximum &&
        random_below(10) < 6)
        write_message_line(regeneration_player_message);

    shared_regeneration_state.focus_actor->stats->current +=
        shared_regeneration_state.focus_actor->level / 10 + 1;
    shared_regeneration_state.focus_actor->stats->current =
        shared_regeneration_state.focus_actor->stats->current <
                shared_regeneration_state.focus_actor->stats->maximum
            ? shared_regeneration_state.focus_actor->stats->current
            : shared_regeneration_state.focus_actor->stats->maximum;
    return 0;
}
