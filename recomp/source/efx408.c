#include "gstate.h"
/* Blessing applier (linked 0x408/0x40b effect construction) recovered from MAJIK.EXE. */

/* Partial view of a creature record (catalog section 3); only the square
   it stands on is read here. */
struct effect408_actor {
    struct effect408_actor far *next;     /* +0x00: pool-record chain */
    struct effect408_actor far *previous; /* +0x04 */
    void far *effects;                    /* +0x08: the creature's effect chain */
    void far *target;                     /* +0x0c: actor link (chase target) */
    void far *quarry;                     /* +0x10: what it has fixed on */
    void far *stats;                      /* +0x14: 28-byte stats/kind block */
    void far *stats_spare;                /* +0x18: role unrecorded */
    void far *slots;                      /* +0x1c: sixteen equipment-slot pointers */
    void far *slots_spare;                /* +0x20: role unrecorded */
    int stored_moves;                     /* +0x24: banked turn credit */
    unsigned char variant;                /* +0x26: variant template index */
    unsigned char kind_index;             /* +0x27: creature-kind index */
    unsigned char level;                  /* +0x28 */
    unsigned char armour;                 /* +0x29 */
    unsigned char shield;                 /* +0x2a */
    unsigned char row;                    /* +0x2b: the square it stands on */
    unsigned char column;                 /* +0x2c */
};

/* Effect record whose magnitude carries the blessing strength. */
struct effect408_source {
    struct effect408_source far *next;     /* +0x00: pool-record chain */
    struct effect408_source far *previous; /* +0x04 */
    int kind;                              /* +0x08: record kind */
    int handler;                           /* +0x0a: handler-table index */
    int flags;                             /* +0x0c: word the event pump dispatches on */
    int tag;                               /* +0x0e: second identifier */
    int strength;                          /* +0x10 */
    int amount;                            /* +0x12: magnitude - the blessing strength */
};

/* Head of a created effect record up to the flags word it arms. */
struct effect408_record {
    struct effect408_record far *next;     /* +0x00: pool-record chain */
    struct effect408_record far *previous; /* +0x04 */
    int kind;                              /* +0x08: record kind */
    int handler;                           /* +0x0a: handler-table index */
    int active;                            /* +0x0c: set to 1 as the record is armed */
};

/*
 * Partial view of the game-state block at the DGROUP base (flat 0x40570);
 * offsets and names follow recomp/NAMING-catalog.md section 11.  Only the
 * hero pointer is read here.
 */
struct effect408_shared_state {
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
    struct effect408_actor far *hero;   /* +0x143: the hero (player) pointer */
};

#define shared_effect408_state \
    (*(struct effect408_shared_state far *)QMAJIK_GAME_DATA_BASE)
extern void far *prepend_effect_record();
extern int create_event_record();
#ifndef QMAJIK_STATUS_TRANSLATION_UNIT
extern struct effect408_record far *create_effect408_record(
    int kind, int strength, int magnitude, int tag, int handler);
extern void link_effect408_records(struct effect408_record far *first,
                                   struct effect408_record far *second);
extern void mark_effect408_position(unsigned char glyph, int row, int column);
#endif
extern int write_message_line();
extern int strcpy();
extern char far *describe_related_owner();
extern int strcat();

#ifndef QMAJIK_NATIVE_DATA_STAT
char effect408_message_buffer[160];
char effect408_actor_prefix[] = "the ";
char effect408_player_message[] = "you are blessed";
char effect408_actor_suffix[] = " is blessed";
#endif

/* Bless the actor: attach a kind-0x7f effect chain - a to-hit bonus (tag
   0x408, amount/4 + 1), a second piece of the full amount on tag 0x40b,
   and a timed hero marker (kind 0x49) - schedule its expiry (amount*30 +
   30 turns, event kind 0x8e), blink '+' over its square, and report who
   was blessed. */
int apply_blessing(struct effect408_actor far *actor,
                    struct effect408_source far *source)
{
    struct effect408_record far *second;
    struct effect408_record far *first;
    struct effect408_record far *third;

    first = prepend_effect_record(actor, 0x7f, 0,
                                   source->amount / 4 + 1, 0x408, 0);
    first->active = 1;
    create_event_record(0, actor, 0, 0, first,
                       source->amount * 30 + 30, 0x8e, 0);

    second = create_effect408_record(0x7f, 0, source->amount, 0x40b, 0);
    second->active = 1;
    link_effect408_records(first, second);

    third = create_effect408_record(0x49, 0, 6, 0, 0);
    link_effect408_records(second, third);
    mark_effect408_position(0x2b, actor->row, actor->column);

    if (shared_effect408_state.hero == actor) {
        write_message_line(effect408_player_message);
    } else {
        strcpy(effect408_message_buffer,
                            effect408_actor_prefix);
        strcat(effect408_message_buffer, describe_related_owner(actor));
        strcat(effect408_message_buffer,
                             effect408_actor_suffix);
        write_message_line(effect408_message_buffer);
    }
    return 1;
}
