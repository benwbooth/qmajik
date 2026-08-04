#include "gstate.h"
/* Definition-driven light effect recovered from MAJIK.EXE. */

/* Partial view of the placed light-bearing record (item family, catalog
   section 6); only the square it lies on is read. */
struct light_position {
    struct light_position far *next;     /* +0x00: pool-record chain */
    struct light_position far *previous; /* +0x04 */
    int level;                           /* +0x08: the clamped level the factory fills */
    unsigned char quality;               /* +0x0a */
    unsigned char appearance;            /* +0x0b: copied from the descriptor */
    unsigned char grade;                 /* +0x0c: copied from the descriptor */
    unsigned char row;                   /* +0x0d: the square it lies on */
    unsigned char column;                /* +0x0e */
};

/* The applying effect record; its kind indexes the master variant table
   (top bit 0x8000 marks the indexed form) and its magnitude carries the
   light amount. */
struct light_source {
    struct light_source far *next;     /* +0x00: pool-record chain */
    struct light_source far *previous; /* +0x04 */
    unsigned int kind;                 /* +0x08: record kind / master-variant index */
    int handler;                       /* +0x0a: handler-table index */
    int flags;                         /* +0x0c: word the event pump dispatches on */
    int tag;                           /* +0x0e: second identifier */
    int strength;                      /* +0x10 */
    int amount;                        /* +0x12: magnitude - the light amount */
};

/* One 33-byte master variant entry (table at 0x4ca50, catalog section 7). */
struct light_definition {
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
    char far *description;             /* +0x1b: expiry/status text ("%s") */
    int variant_tail;                  /* +0x1f: role unrecorded */
};

/* Head of a created effect record up to the flags word it arms. */
struct light_record {
    struct light_record far *next;     /* +0x00: pool-record chain */
    struct light_record far *previous; /* +0x04 */
    int kind;                          /* +0x08: record kind */
    int handler;                       /* +0x0a: handler-table index */
    int active;                        /* +0x0c: set to 1 as the record is armed */
};

/*
 * Partial view of the game-state block at the DGROUP base (flat 0x40570);
 * offsets and names follow recomp/NAMING-catalog.md section 11.  Only the
 * hero pointer is read here.
 */
struct light_shared_state {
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
    void far *hero;                     /* +0x143: the hero (player) pointer */
};

extern unsigned char master_variant_table_end;
/* The 33-byte master variant table at 0x4ca50 (the anchor public sits
   4257 bytes past its base). */
#define light_definitions \
    ((struct light_definition far *)(&master_variant_table_end - 4257U))
#define shared_light_state \
    (*(struct light_shared_state far *)QMAJIK_GAME_DATA_BASE)
extern void far *attach_item_effect();
#ifndef QMAJIK_STATUS_TRANSLATION_UNIT
extern struct light_record far *create_light_record(
    int kind, int strength, int magnitude, int tag, int handler);
extern void link_light_records(struct light_record far *first,
                               struct light_record far *second);
#endif
extern int position_is_in_view(int row, int column);
extern int can_see_coordinate();
extern int sprintf();
extern int write_message_line();
extern void apply_effect_at_compact_position(struct light_position far *position,
                               struct light_record far *record);
extern int create_event_record();

#ifndef QMAJIK_NATIVE_DATA_STAT
char light_message_buffer[157];
char light_message_format[] = "you see the light %s";
#endif

/* Attach the variant's light effect to the placed record - an arrival
   piece (tag 0x3f0) and a linked leaving piece (tag 0x3ee), both of
   (amount/10 + 1)*25 magnitude - report it when the square is in the
   hero's sight, spread it at the square, and schedule its expiry after
   duration + amount*200 turns (event kind 0x92). */
int apply_light(struct light_position far *position,
                struct light_source far *source)
{
    struct light_record far *second;
    struct light_record far *first;
    register unsigned int definition;

    definition = source->kind & 0x7fff;
    first = attach_item_effect(
        position, light_definitions[definition].effect_kind, 0,
        (source->amount / 10 + 1) * 25, 0x3f0, 0x6c);
    first->active = 1;
    second = create_light_record(
        light_definitions[definition].effect_kind, 0,
        (source->amount / 10 + 1) * 25, 0x3ee, 0x6d);
    link_light_records(first, second);

    if (position_is_in_view(position->row, position->column) != 0 &&
        can_see_coordinate(shared_light_state.hero,
                            position->row, position->column) != 0) {
        sprintf(light_message_buffer, light_message_format,
                             light_definitions[definition].description);
        write_message_line(light_message_buffer);
    }

    apply_effect_at_compact_position(position, first);
    create_event_record(0, 0, 0, position, first,
                   light_definitions[definition].duration +
                       source->amount * 200,
                   0x92, 0);
    return 0;
}
