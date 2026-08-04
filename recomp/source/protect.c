#include "gstate.h"
/* Definition-driven protection effect recovered from MAJIK.EXE. */

/* Partial view of a creature record (catalog section 3); only the square
   it stands on is read here. */
struct protection_actor {
    struct protection_actor far *next;     /* +0x00: pool-record chain */
    struct protection_actor far *previous; /* +0x04 */
    void far *effects;                     /* +0x08: the creature's effect chain */
    void far *target;                      /* +0x0c: actor link (chase target) */
    void far *quarry;                      /* +0x10: what it has fixed on */
    void far *stats;                       /* +0x14: 28-byte stats/kind block */
    void far *stats_spare;                 /* +0x18: role unrecorded */
    void far *slots;                       /* +0x1c: sixteen equipment-slot pointers */
    void far *slots_spare;                 /* +0x20: role unrecorded */
    int stored_moves;                      /* +0x24: banked turn credit */
    unsigned char variant;                 /* +0x26: variant template index */
    unsigned char kind_index;              /* +0x27: creature-kind index */
    unsigned char level;                   /* +0x28 */
    unsigned char armour;                  /* +0x29 */
    unsigned char shield;                  /* +0x2a */
    unsigned char row;                     /* +0x2b: the square it stands on */
    unsigned char column;                  /* +0x2c */
};

/* The applying effect record; its kind indexes the master variant table
   and its magnitude carries the protection strength. */
struct protection_source {
    struct protection_source far *next;     /* +0x00: pool-record chain */
    struct protection_source far *previous; /* +0x04 */
    unsigned int kind;                      /* +0x08: record kind / master-variant index */
    int handler;                            /* +0x0a: handler-table index */
    int flags;                              /* +0x0c: word the event pump dispatches on */
    int tag;                                /* +0x0e: second identifier */
    int strength;                           /* +0x10 */
    int amount;                             /* +0x12: magnitude - the protection strength */
};

/* One 33-byte master variant entry (table at 0x4ca50, catalog section 7). */
struct protection_definition {
    char variant_head[4];              /* +0x00: role unrecorded */
    int glyph;                         /* +0x04: the variant's glyph word */
    char glyph_tail[3];                /* +0x06: role unrecorded */
    int expiry_flags;                  /* +0x09 */
    int strength;                      /* +0x0b */
    int variant_handler;               /* +0x0d */
    int on_lying_kind;                 /* +0x0f: effect run while lying on the ground */
    int on_creature_kind;              /* +0x11: effect run while on a creature */
    int always_kind;                   /* +0x13: effect run either way */
    int effect_kind;                   /* +0x15: the effect kind this variant applies */
    int expiry_clear_mask;             /* +0x17 */
    int duration;                      /* +0x19: base duration of the effect */
    char far *description;             /* +0x1b: expiry/status text */
    int effect_value;                  /* +0x1f: trailing word of the created effect */
};

/* Head of a created effect record up to the flags word it arms. */
struct protection_record {
    struct protection_record far *next;     /* +0x00: pool-record chain */
    struct protection_record far *previous; /* +0x04 */
    int kind;                               /* +0x08: record kind */
    int handler;                            /* +0x0a: handler-table index */
    int active;                             /* +0x0c: set to 1 as the record is armed */
};

/*
 * Partial view of the game-state block at the DGROUP base (flat 0x40570);
 * offsets and names follow recomp/NAMING-catalog.md section 11.  Only the
 * hero pointer is read here.
 */
struct protection_shared_state {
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
    struct protection_actor far *hero;  /* +0x143: the hero (player) pointer */
};

extern unsigned char master_variant_table_end;
/* The 33-byte master variant table at 0x4ca50 (the anchor public sits
   4257 bytes past its base). */
#define protection_definitions \
    ((struct protection_definition far *)(&master_variant_table_end - 4257U))
#define shared_protection_state \
    (*(struct protection_shared_state far *)QMAJIK_GAME_DATA_BASE)
extern void far *prepend_effect_record();
extern int create_event_record();
#ifndef QMAJIK_STATUS_TRANSLATION_UNIT
extern struct protection_record far *create_protection_record(
    int kind, int strength, int magnitude, int tag, int handler);
extern void link_protection_records(struct protection_record far *first,
                                    struct protection_record far *second);
extern void mark_protection_position(unsigned char glyph, int row, int column);
#endif
extern int strcpy();
extern int strcat();
extern char far *describe_related_owner();
extern int write_message_line();

#ifndef QMAJIK_NATIVE_DATA_STAT
char protection_message_buffer[157];
char protection_prefix[] = "the ";
char protection_player_message[] = "you are protected";
char protection_suffix[] = " is protected";
#endif

/* Protect the actor with the variant's effect kind: a -2*amount piece on
   tag 0x411 paired with a +2*amount piece on tag 0x412 (the total the
   resist roll sums), expiring after amount*6 turns (event kind 0x8e);
   blink '+' over its square and report who is protected. */
int apply_protection(struct protection_actor far *actor,
                     struct protection_source far *source)
{
    struct protection_record far *second;
    struct protection_record far *first;
    register unsigned int definition;

    definition = source->kind & 0x7fff;
    first = prepend_effect_record(
        actor, protection_definitions[definition].effect_kind, 0,
        source->amount * -2, 0x411,
        protection_definitions[definition].effect_value);
    first->active = 1;
    create_event_record(0, actor, 0, 0, first,
                        source->amount * 6, 0x8e, 0);

    second = create_protection_record(
        protection_definitions[definition].effect_kind, 0,
        source->amount << 1, 0x412,
        protection_definitions[definition].effect_value);
    link_protection_records(first, second);
    mark_protection_position(0x2b, actor->row, actor->column);

    if (shared_protection_state.hero == actor) {
        write_message_line(protection_player_message);
    } else {
        strcpy(protection_message_buffer,
                                 protection_prefix);
        strcat(protection_message_buffer,
                                  describe_related_owner(actor));
        strcat(protection_message_buffer,
                                  protection_suffix);
        write_message_line(protection_message_buffer);
    }
    return 1;
}
