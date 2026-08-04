#include "gstate.h"
/* Definition-scaled record splitting recovered from MAJIK.EXE. */

/* The triggering effect record; kind picks the split recipe. */
struct split_source {
    void far *next;                       /* +0x00 chain link */
    void far *previous;                   /* +0x04 backward link */
    unsigned int kind;                    /* +0x08 kind word; low 15 bits index the definitions */
    unsigned int handler;                 /* +0x0a handler table index */
    unsigned int flags;                   /* +0x0c attach flags */
    unsigned int tag;                     /* +0x0e second identifier */
    unsigned int strength;                /* +0x10 */
    int amount;                           /* +0x12 magnitude */
};

/* Master variant table entry (33 bytes); only the divisor is read. */
struct split_definition {
    char before_divisor[3];               /* +0x00 leading bytes, unread here */
    unsigned char divisor;                /* +0x03 spread divisor for the bounded area */
    unsigned char glyph;                  /* +0x04 display glyph */
    char far *name;                       /* +0x05 the definition's name */
    unsigned int flags;                   /* +0x09 behaviour flags */
    unsigned int strength;                /* +0x0b */
    unsigned int handler;                 /* +0x0d handler number */
    unsigned int map_object_handler;      /* +0x0f run while lying on the map */
    unsigned int actor_handler;           /* +0x11 run while on a creature */
    unsigned int direct_handler;          /* +0x13 always run */
    unsigned int record_kind;             /* +0x15 effect kind it creates */
    unsigned int clear_mask;              /* +0x17 state bits its expiry clears */
    unsigned int duration_scale;          /* +0x19 */
    char far *description;                /* +0x1b condition text */
    unsigned int record_handler;          /* +0x1f handler stored into created records */
};

/* The scratch record reused for every burst. */
struct split_record {
    void far *next;                       /* +0x00 chain link */
    void far *previous;                   /* +0x04 backward link */
    int kind;                             /* +0x08 kind word, rewritten between bursts */
    unsigned int handler;                 /* +0x0a handler table index */
    unsigned int flags;                   /* +0x0c attach flags */
    unsigned int tag;                     /* +0x0e second identifier */
    unsigned int strength;                /* +0x10 */
    int amount;                           /* +0x12 magnitude */
};

/* Game-state block view; only the hero pointer is used. */
struct split_shared_state {
    char before_hero[0x143];              /* the game-state block head — unread here */
    void far *hero;                       /* +0x143 the hero pointer */
};

extern unsigned char type_data_tail;
#define split_definitions \
    ((struct split_definition far *)(&type_data_tail - 4257U))
#define shared_split_state \
    (*(struct split_shared_state far *)QMAJIK_GAME_DATA_BASE)

/* Burst a source record into several bounded areas at the square: the
   main burst (kind 0x803e for source 0x804f, 0x803d for 0x8051, else
   0x803f) covers amount/divisor squares, then half-sized 0x802a and
   0x801f bursts follow, plus a kind-specific extra (0x8020 for 0x804f,
   0x8014 for 0x8051).  The scratch record is freed and the view around
   the hero refreshed. */
int split_source_records(struct split_source far *source,
                         int row, int column)
{
    struct split_record far *record;
    register int count;
    register unsigned int source_kind;

    play_sound_effect(0x0e);
    source_kind = source->kind;
    count = source->amount /
            split_definitions[source_kind & 0x7fff].divisor;

    if (source_kind == 0x804f)
        record = create_word_record(0x803e, 0, source->amount, 0, 0);
    else if (source_kind == 0x8051)
        record = create_word_record(0x803d, 0, source->amount, 0, 0);
    else
        record = create_word_record(0x803f, 0, source->amount, 0, 0);

    apply_bounded_area(record, count, row, column);
    record->amount = source->amount / 2 + 1;
    record->kind = 0x802a;
    apply_bounded_area(record, count / 2 + 1, row, column);
    record->kind = 0x801f;
    apply_bounded_area(record, count / 2 + 1, row, column);

    if (source_kind == 0x804f) {
        record->kind = 0x8020;
        apply_bounded_area(record, count / 7 + 1, row, column);
    } else if (source_kind == 0x8051) {
        record->kind = 0x8014;
        apply_bounded_area(record, count / 2 + 1, row, column);
    }

    recycle_node_chain(record);
    refresh_actor_view_edges(shared_split_state.hero);
    return 1;
}


#undef shared_split_state
#undef split_definitions
