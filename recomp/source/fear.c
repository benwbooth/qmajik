#include "gstate.h"
/* Fear application, resistance, and reduction recovered from MAJIK.EXE. */

/* Record head of whatever carries the effect chain being trimmed. */
struct fear_owner {
    struct fear_owner far *next;     /* +0x00: pool-record chain */
    struct fear_owner far *previous; /* +0x04 */
    void far *effects;               /* +0x08: its effect chain */
};

/* Effect record whose magnitude carries the fear amount. */
struct fear_record {
    struct fear_record far *next;     /* +0x00: pool-record chain */
    struct fear_record far *previous; /* +0x04 */
    int kind;                         /* +0x08: record kind */
    int handler;                      /* +0x0a: handler-table index */
    int flags;                        /* +0x0c: word the event pump dispatches on */
    int tag;                          /* +0x0e: second identifier */
    int strength;                     /* +0x10 */
    int amount;                       /* +0x12: magnitude - the fear amount */
};

/* Partial view of a creature record (catalog section 3). */
struct fear_actor {
    struct fear_actor far *next;       /* +0x00: pool-record chain */
    struct fear_actor far *previous;   /* +0x04 */
    struct fear_record far *effects;   /* +0x08: the creature's effect chain */
    void far *target;                  /* +0x0c: actor link (chase target) */
    void far *quarry;                  /* +0x10: what it has fixed on */
    void far *stats;                   /* +0x14: 28-byte stats/kind block */
    void far *inventory;             /* +0x18 carried-item chain */
    void far *slots;                   /* +0x1c: sixteen equipment-slot pointers */
    int allocator_cleared_words[QMAJIK_ALLOCATOR_CLEARED_WORDS];             /* +0x20 allocator-cleared words; no gameplay reader recovered */
    int stored_moves;                  /* +0x24: banked turn credit */
    unsigned char variant;             /* +0x26: variant template index */
    unsigned char kind_index;          /* +0x27: creature-kind index */
    unsigned char level;               /* +0x28: level; adds into the fear-resist roll */
    unsigned char armour;              /* +0x29 */
    unsigned char shield;              /* +0x2a */
    unsigned char row;                 /* +0x2b: the square it stands on */
    unsigned char column;              /* +0x2c */
};

/*
 * Partial view of the game-state block at the DGROUP base (flat 0x40570);
 * offsets and names follow recomp/NAMING-catalog.md section 11.  Only the
 * hero pointer is read here.
 */
struct fear_shared_state {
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
    struct fear_actor far *hero;        /* +0x143: the hero (player) pointer */
};

extern void far *find_record_by_kind();
extern int detach_and_free_effect();
extern int write_message_line();
#define shared_fear_state \
    (*(struct fear_shared_state far *)QMAJIK_GAME_DATA_BASE)
extern int count_effect_amount();
extern int random_below();
extern long find_visible_actor();
extern int strcpy();
extern int strcat();
extern void far *prepend_effect_record();
extern int create_event_record();
#ifndef QMAJIK_STATUS_TRANSLATION_UNIT
extern void start_actor_fleeing();
#endif

#ifndef QMAJIK_NATIVE_DATA_STAT
static char no_fear_message[] = "you are not afraid";
static char less_fear_message[] = "you are less afraid";
static char player_subject[] = "you are";
static char other_subject[] = "it is";
static char resisted_running_message[] =
    " really scared, but resist running";
static char more_afraid_message[] = " more afraid";
static char courageous_message[] = "you feel courageous";
static char message_buffer[160];
#endif

/* Consume the item's amount against the owner's fear records (kind 0x38),
   removing exhausted ones, and report whether any fear remains. */
int reduce_fear(struct fear_owner far *owner, struct fear_record far *item)
{
    struct fear_record far *record;
    int remaining = item->amount;

    record = find_record_by_kind(owner->effects, 0x38);
    while (record != 0 && remaining > 0) {
        remaining = remaining - record->amount;
        if (remaining >= 0) {
            detach_and_free_effect(owner, record);
            record = find_record_by_kind(owner->effects, 0x38);
        }
        else
            record->amount -= item->amount;
    }
    if (record == 0)
        write_message_line(no_fear_message);
    else
        write_message_line(less_fear_message);
    return 0;
}

/* Roll d100 + modifier against the actor's fear resistance (its kind-0x2a
   effect total plus its level); on success report the shrug when visible
   and return 1. */
int resist_fear(struct fear_actor far *actor, int modifier)
{
    register int resistance;

    resistance = count_effect_amount(actor, 0x2a);
    resistance += actor->level;
    if (random_below(100) + modifier < resistance) {
        if (shared_fear_state.hero != actor &&
            find_visible_actor(shared_fear_state.hero->row,
                              shared_fear_state.hero->column,
                              actor->row, actor->column) == 0)
            return 1;

        if (shared_fear_state.hero == actor)
            strcpy(message_buffer, player_subject);
        else
            strcpy(message_buffer, other_subject);
        strcat(message_buffer, resisted_running_message);
        write_message_line(message_buffer);
        return 1;
    }
    return 0;
}

/* Unless resisted, attach a fear record (kind 0x38) that expires after
   amount*3 turns (event kind 0x8e), report it when visible, and once the
   fear total passes 75 start the actor fleeing unless it already runs
   (kind 0xa9 flee action). */
int apply_fear(struct fear_actor far *actor,
               struct fear_record far *source)
{
    struct fear_record far *fear;
    register int total;

    if (resist_fear(actor, 0) == 0) {
        fear = prepend_effect_record(actor, 0x38, 0, source->amount, 0, 0);
        create_event_record(0, actor, 0, 0, fear,
                            source->amount * 3, 0x8e, 0);

        if (shared_fear_state.hero == actor ||
            find_visible_actor(shared_fear_state.hero->row,
                              shared_fear_state.hero->column,
                              actor->row, actor->column) != 0) {
            if (shared_fear_state.hero == actor)
                strcpy(message_buffer, player_subject);
            else
                strcpy(message_buffer, other_subject);
            strcat(message_buffer, more_afraid_message);
            write_message_line(message_buffer);
        }

        total = count_effect_amount(actor, 0x38);
        if (total > 0x4b) {
            if ((fear = find_record_by_kind(actor->effects, 0xa9)) == 0)
                start_actor_fleeing(actor, source);
        }
    } else if (shared_fear_state.hero == actor) {
        write_message_line(courageous_message);
    }
    return 1;
}
