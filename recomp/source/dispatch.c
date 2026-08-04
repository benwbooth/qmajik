#include "gstate.h"
/* Linked effect-handler dispatch recovered from MAJIK.EXE. */

/* Effect-record view (catalog 1); the handler word indexes the handler
   table at 0x4E121. */
struct effect_record {
    struct effect_record far *next;       /* +0x00 chain link */
    struct effect_record far *previous;   /* +0x04 backward link */
    unsigned int kind;                    /* +0x08 record kind */
    int handler;                          /* +0x0a handler table index */
};

/* Item-record view (catalog 6); the effect chain hangs at +0x14. */
struct effect_owner {
    struct effect_owner far *next;        /* +0x00 chain link */
    struct effect_owner far *previous;    /* +0x04 backward link */
    int level;                            /* +0x08 clamped item level */
    unsigned char quality;                /* +0x0a */
    unsigned char appearance;             /* +0x0b copied from the descriptor */
    unsigned char grade;                  /* +0x0c copied from the descriptor */
    unsigned char row;                    /* +0x0d the square it lies on */
    unsigned char column;                 /* +0x0e */
    unsigned char variant;                /* +0x0f variant within the kind's table */
    unsigned int flags;                   /* +0x10 item flags */
    unsigned char kind;                   /* +0x12 kind within the class table */
    unsigned char object_class;           /* +0x13 which class table */
    struct effect_record far *effects;    /* +0x14 the item's effect chain */
};

/* Pool-record header view (catalog 1); dispatched on its kind word. */
struct kind_node {
    struct kind_node far *next;           /* +0x00 chain link */
    struct kind_node far *previous;       /* +0x04 backward link */
    unsigned int kind;                    /* +0x08 kind word; low bits index the variant table */
};

/* Master variant-table entry, 33 bytes (image 0x4CA50; catalog 7);
   only the handler word is read here. */
struct kind_descriptor {
    unsigned char before_divisor[3];      /* +0x00 small constants; no reader recovered here */
    unsigned char amount_divisor;         /* +0x03 scales a record's magnitude down */
    unsigned char glyph;                  /* +0x04 glyph drawn while the effect travels */
    char far *name;                       /* +0x05 the variant's display name */
    unsigned int flags;                   /* +0x09 flag word */
    unsigned int strength;                /* +0x0b master strength word */
    int handler;                          /* +0x0d handler-table index (table at 0x4E121) */
    int on_lying_handler;                 /* +0x0f handler run on what lies at the square */
    int on_creature_handler;              /* +0x11 handler run on the creature at the square */
    int always_handler;                   /* +0x13 handler always run for the square */
    int effect_kind;                      /* +0x15 kind of the per-square record a spread updates */
    unsigned int clear_mask;              /* +0x17 expiry clear mask */
    char before_gone_text[2];             /* +0x19 no reader recovered */
    char far *gone_text;                  /* +0x1b expiry message */
    char entry_tail[2];                   /* +0x1f no reader recovered */
};

/* Game-state block view (DGROUP, flat 0x40570; catalog 11). */
struct dispatch_shared_state {
    char game_state_head[0x135];          /* view metrics, tables, queues — unread here */
    void far *acting_creature;            /* +0x135 creature whose turn is being taken */
};

typedef int (far *effect_handler)(int record_offset, int record_segment,
                                  struct effect_record far *effect,
                                  int value);

#if !defined(QMAJIK_PART) || QMAJIK_PART == 2
extern unsigned char master_variant_table_end;
/* The handler table at image 0x4E121 (54B5:16D1), four bytes a slot. */
#define effect_handlers \
    ((effect_handler far *)(&master_variant_table_end + 1584U))
#endif
typedef int (far *kind_handler)(void far *context,
                                struct kind_node far *node);
#if !defined(QMAJIK_PART) || QMAJIK_PART == 1
#ifdef QMAJIK_TYPEDATA_EXTERNAL
#include "typeview.h"
#define kind_descriptors ((struct kind_descriptor near *)QMAJIK_TYPE_BYTES)
#define kind_handlers ((kind_handler near *)(QMAJIK_TYPE_BYTES + 5841))
#else
struct kind_descriptor kind_descriptors[1];
kind_handler kind_handlers[1];
#endif
#endif
#define dispatch_shared \
    (*(struct dispatch_shared_state far *)QMAJIK_GAME_DATA_BASE)
extern int play_sound_effect(int mode);
extern void far *find_record_by_kind();
extern int random_below(int limit);

#if !defined(QMAJIK_PART) || QMAJIK_PART == 1
/* Dispatch a record to its variant's handler (+0x0d of the 33-byte
   entry its kind selects), passing the acting creature in place of the
   caller's first argument. */
int dispatch_kind_descriptor(void far *ignored_argument,
                             struct kind_node far *node)
{
    kind_handlers[kind_descriptors[node->kind & 0x7fff].handler](
        dispatch_shared.acting_creature, node);
    return 1;
}
#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == 2
/* Walk the owner's effect chain for kind-0x408 (to-hit family) records,
   letting each one's handler adjust the running value; the two leading
   words — a far record pointer split in half — pass through untouched.
   Plays sound-effect mode 4 first and adds a final 1d2 to the total. */
int run_to_hit_handlers(int record_offset, int record_segment,
                            struct effect_owner far *owner, int value)
{
    struct effect_record far *effect;
    register int result;

    result = value;
    play_sound_effect(4);
    effect = owner->effects;
    while (effect != 0) {
        effect = find_record_by_kind(effect, 0x408);
        if (effect == 0)
            break;
        if (effect->handler != 0)
            result = effect_handlers[effect->handler](
                record_offset, record_segment, effect, result);
        if (effect != 0)
            effect = effect->next;
    }
    return 3 - random_below(2) + result;
}
#endif
