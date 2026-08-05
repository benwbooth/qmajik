#include "gstate.h"
/* Actor curse-effect application recovered from MAJIK.EXE. */

/* Partial view of a creature record (catalog section 3); only the square
   it stands on is read here. */
struct curseapp_actor {
    struct curseapp_actor far *next;     /* +0x00: pool-record chain */
    struct curseapp_actor far *previous; /* +0x04 */
    void far *effects;                   /* +0x08: the creature's effect chain */
    void far *target;                    /* +0x0c: actor link (chase target) */
    void far *quarry;                    /* +0x10: what it has fixed on */
    void far *stats;                     /* +0x14: 28-byte stats/kind block */
    void far *inventory;               /* +0x18 carried-item chain */
    void far *slots;                     /* +0x1c: sixteen equipment-slot pointers */
    int allocator_cleared_words[QMAJIK_ALLOCATOR_CLEARED_WORDS];               /* +0x20 allocator-cleared words; no gameplay reader recovered */
    int stored_moves;                    /* +0x24: banked turn credit */
    unsigned char variant;               /* +0x26: variant template index */
    unsigned char kind_index;            /* +0x27: creature-kind index */
    unsigned char level;                 /* +0x28 */
    unsigned char armour;                /* +0x29 */
    unsigned char shield;                /* +0x2a */
    unsigned char row;                   /* +0x2b: the square it stands on */
    unsigned char column;                /* +0x2c */
};

/* Effect record whose magnitude carries the curse strength. */
struct curseapp_source {
    struct curseapp_source far *next;     /* +0x00: pool-record chain */
    struct curseapp_source far *previous; /* +0x04 */
    qmajik_effect_kind kind;              /* +0x08: record kind */
    qmajik_effect_handler handler;        /* +0x0a: handler-table index */
    int flags;                            /* +0x0c: word the event pump dispatches on */
    qmajik_effect_tag tag;                /* +0x0e: second identifier */
    int strength;                         /* +0x10 */
    int amount;                           /* +0x12: magnitude - the curse strength */
};

/* Head of a created effect record up to the flags word it arms. */
struct curseapp_record {
    struct curseapp_record far *next;     /* +0x00: pool-record chain */
    struct curseapp_record far *previous; /* +0x04 */
    qmajik_effect_kind kind;              /* +0x08: record kind */
    qmajik_effect_handler handler;        /* +0x0a: handler-table index */
    int active;                           /* +0x0c: set to 1 as the record is armed */
};

/*
 * Partial view of the game-state block at the DGROUP base (flat 0x40570);
 * offsets and names follow recomp/NAMING-catalog.md section 11.  Only the
 * hero pointer is read here.
 */
struct curseapp_shared_state {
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
    struct curseapp_actor far *hero;    /* +0x143: the hero (player) pointer */
};

#define shared_curseapp_state \
    (*(struct curseapp_shared_state far *)QMAJIK_GAME_DATA_BASE)
extern void far *prepend_effect_record();
extern int create_event_record();
#ifndef QMAJIK_STATUS_TRANSLATION_UNIT
extern struct curseapp_record far *create_curseapp_record(
    qmajik_effect_kind kind, int strength, int magnitude,
    qmajik_effect_tag tag, qmajik_effect_handler handler);
extern void link_curseapp_records(struct curseapp_record far *record,
                                  struct curseapp_record far *following);
extern void mark_curseapp_position(unsigned char glyph, int row, int column);
#endif
extern int strcpy();
extern int strcat();
extern char far *describe_related_owner();
extern int write_message_line();

#ifndef QMAJIK_NATIVE_DATA_STAT
char curseapp_message_buffer[157];
char curseapp_prefix[] = "the ";
char curseapp_player_message[] = "you are cursed";
char curseapp_suffix[] = " is cursed";
#endif

/* Curse the actor: attach a kind-0x80 effect chain to it - a to-hit
   penalty (tag 0x408, -(amount/5 + 1)), a second -amount piece on tag
   0x40b, and a timed hero marker (kind 0x49) - schedule its expiry
   (amount*20 + 30 turns, event kind 0x8e), blink 'p' over its square,
   and report who was cursed. */
int apply_actor_curse(struct curseapp_actor far *actor,
                      struct curseapp_source far *source)
{
    struct curseapp_record far *secondary_penalty;
    struct curseapp_record far *primary_penalty;
    struct curseapp_record far *timed_marker;

    primary_penalty = prepend_effect_record(
        actor, QMAJIK_EFFECT_ACTOR_CURSE, 0,
        (source->amount / QMAJIK_CURSE_AMOUNT_DIVISOR +
         QMAJIK_CURSE_BASE_PENALTY) * -1,
        QMAJIK_TAG_TO_HIT_BONUS, QMAJIK_HANDLER_NONE);
    primary_penalty->active = QMAJIK_RECORD_RUN_CONTINUES;
    create_event_record(0, actor, 0, 0, primary_penalty,
                      source->amount * QMAJIK_CURSE_TURNS_PER_AMOUNT +
                          QMAJIK_CURSE_BASE_TURNS,
                      QMAJIK_HANDLER_TOUCH_EXPIRY, 0);

    secondary_penalty = create_curseapp_record(
        QMAJIK_EFFECT_ACTOR_CURSE, 0, source->amount * -1,
        QMAJIK_TAG_TOUCH_SECONDARY, QMAJIK_HANDLER_NONE);
    secondary_penalty->active = QMAJIK_RECORD_RUN_CONTINUES;
    link_curseapp_records(primary_penalty, secondary_penalty);
    timed_marker = create_curseapp_record(
        QMAJIK_EFFECT_TIMED_HERO_MARKER, 0,
        QMAJIK_CURSE_MARKER_MAGNITUDE,
        QMAJIK_TAG_NONE, QMAJIK_HANDLER_NONE);
    link_curseapp_records(secondary_penalty, timed_marker);
    mark_curseapp_position(QMAJIK_CURSE_GLYPH,
                           actor->row, actor->column);

    if (shared_curseapp_state.hero == actor) {
        write_message_line(curseapp_player_message);
    } else {
        strcpy(curseapp_message_buffer, curseapp_prefix);
        strcat(curseapp_message_buffer,
                                describe_related_owner(actor));
        strcat(curseapp_message_buffer, curseapp_suffix);
        write_message_line(curseapp_message_buffer);
    }
    return 1;
}
